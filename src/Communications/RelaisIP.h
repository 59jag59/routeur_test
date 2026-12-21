// *****************************************************************************
// *  RELAIS HTTP LOCAL pour le dashboard (variables perso)                     *
// *  Un appareil du réseau local sans en-tête CORS (OpenDTU, Shelly, ...) ne    *
// *  peut pas être lu directement par le navigateur. Le dashboard appelle       *
// *    GET /RelaisIP?url=http://192.168.1.97/api/livedata/status               *
// *  et le routeur renvoie la DERNIÈRE réponse lue de cet appareil.            *
// *                                                                            *
// *  - Lectures faites par une tâche à part (jamais dans le serveur web, qui    *
// *    ne doit pas bloquer) : 1 lecture / 2 s par URL, timeout 2 s.             *
// *  - Seulement des adresses http:// du RÉSEAU LOCAL (192.168.x.x, 10.x.x.x,   *
// *    172.16-31.x.x) : le routeur ne sert pas de relais vers Internet.         *
// *  - 8 URL au plus (jag) ; une URL plus demandée depuis 60 s est oubliée.    *
// *  - jag : appareil qui ne répond pas -> nouvel essai après 5, 10, 20... 60 s *
// *    (il ne ralentit plus la relecture des autres) et réponse 504 au         *
// *    dashboard (au lieu de 202 sans fin).                                    *
// *  - Réponse limitée à 8 ko. Première demande : réponse vide (lecture en      *
// *    cours), le dashboard réessaie.                                          *
// *****************************************************************************
#pragma once
#include "freertos/idf_additions.h" // xTaskCreatePinnedToCoreWithCaps
#include <Arduino.h>
#include <HTTPClient.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

#define RELAIS_NB 8   // jag : 4 -> 8. Avec plus de 4 sources LAN (Shelly, OpenDTU x4...), les emplacements
                      // se volaient entre eux : reponse effacee a chaque fois -> 202 vide -> variables perso tres lentes
#define RELAIS_MAX_OCTETS 8192
#define RELAIS_PERIODE_MS 2000
#define RELAIS_OUBLI_MS 60000

struct RelaisEntree {
  String url;
  String rep;
  uint32_t tDemande = 0;
  uint32_t tLu = 0;
  bool ok = false;
  uint8_t nEchec = 0;      // jag : lectures ratees de suite (appareil eteint, mauvaise IP...)
  uint32_t attente = 0;    // jag : delai avant le prochain essai apres un echec
};
static RelaisEntree RelaisTab[RELAIS_NB];
static SemaphoreHandle_t RelaisMutex = nullptr;

// http://a.b.c.d[:port]/... avec a.b.c.d privée
static bool RelaisUrlPermise(const String &u) {
  if (!u.startsWith("http://") || u.length() > 200) return false;
  int fin = u.indexOf('/', 7);
  String hote = (fin < 0) ? u.substring(7) : u.substring(7, fin);
  int dp = hote.indexOf(':');
  if (dp >= 0) hote = hote.substring(0, dp);
  int o[4], n = sscanf(hote.c_str(), "%d.%d.%d.%d", &o[0], &o[1], &o[2], &o[3]);
  if (n != 4) return false;
  for (int i = 0; i < 4; i++)
    if (o[i] < 0 || o[i] > 255) return false;
  return (o[0] == 192 && o[1] == 168) || (o[0] == 10) || (o[0] == 172 && o[1] >= 16 && o[1] <= 31);
}

static void RelaisTache(void *) {
  for (;;) {
    for (int i = 0; i < RELAIS_NB; i++) {
      String url;
      xSemaphoreTake(RelaisMutex, portMAX_DELAY);
      RelaisEntree &E = RelaisTab[i];
      if (E.url != "" && millis() - E.tDemande > RELAIS_OUBLI_MS) { // plus demandée : on oublie
        E.url = ""; E.rep = ""; E.ok = false; E.nEchec = 0; E.attente = 0;
      }
      if (E.url != "" && E.nEchec > 0 && millis() - E.tLu < E.attente) { // jag : appareil injoignable, on attend
        xSemaphoreGive(RelaisMutex);
        continue;
      }
      if (E.url != "" && (!E.ok || millis() - E.tLu >= RELAIS_PERIODE_MS)) url = E.url;
      xSemaphoreGive(RelaisMutex);
      if (url == "") continue;

      String corps;
      bool ok = false;
      HTTPClient http;
      http.setTimeout(2000);
      http.setConnectTimeout(2000);
      if (http.begin(url)) {
        int code = http.GET();
        if (code > 0) {
          corps = http.getString();
          if (corps.length() > RELAIS_MAX_OCTETS) corps = corps.substring(0, RELAIS_MAX_OCTETS);
          ok = true;
        }
        http.end();
      }
      xSemaphoreTake(RelaisMutex, portMAX_DELAY);
      if (RelaisTab[i].url == url) {
        RelaisTab[i].tLu = millis();
        if (ok) { RelaisTab[i].rep = corps; RelaisTab[i].ok = true; RelaisTab[i].nEchec = 0; RelaisTab[i].attente = 0; }
        else { // jag : echec -> attente 5 s, 10 s, 20 s, 40 s, puis 60 s maxi (la derniere bonne reponse reste servie)
          if (RelaisTab[i].nEchec < 250) RelaisTab[i].nEchec++;
          uint32_t a = 5000UL << min((int)RelaisTab[i].nEchec - 1, 4);
          RelaisTab[i].attente = min(a, (uint32_t)60000UL);
        }
      }
      xSemaphoreGive(RelaisMutex);
      vTaskDelay(pdMS_TO_TICKS(20));
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

static void Init_RelaisIP(AsyncWebServer &srv) {
  if (RelaisMutex == nullptr) {
    RelaisMutex = xSemaphoreCreateMutex();
    // cœur 1, priorité basse : ne gêne ni la mesure (cœur 0) ni le triac
    // jag : pile de la tache en PSRAM (8 Mo libres) pour garder la RAM interne (rare) au WiFi, TLS, serveur web
    if (xTaskCreatePinnedToCoreWithCaps(RelaisTache, "RelaisIP", 8192, nullptr, 1, nullptr, 1, MALLOC_CAP_SPIRAM) != pdPASS)
      xTaskCreatePinnedToCore(RelaisTache, "RelaisIP", 8192, nullptr, 1, nullptr, 1); // pas de PSRAM : RAM interne
  }
  srv.on("/RelaisIP", HTTP_GET, [](AsyncWebServerRequest *request) {
    String url = request->hasParam("url") ? request->getParam("url")->value() : "";
    if (!RelaisUrlPermise(url)) {
      request->send(400, "text/plain", "RelaisIP : seulement http://IP-du-reseau-local/...");
      return;
    }
    String rep;
    bool ok = false;
    xSemaphoreTake(RelaisMutex, portMAX_DELAY);
    int k = -1;
    for (int i = 0; i < RELAIS_NB; i++)
      if (RelaisTab[i].url == url) { k = i; break; }
    if (k < 0) { // nouvelle URL : emplacement libre, sinon le moins récemment demandé
      k = 0;
      for (int i = 0; i < RELAIS_NB; i++) {
        if (RelaisTab[i].url == "") { k = i; break; }
        if (RelaisTab[i].tDemande < RelaisTab[k].tDemande) k = i;
      }
      RelaisTab[k].url = url; RelaisTab[k].rep = ""; RelaisTab[k].ok = false; RelaisTab[k].tLu = 0;
      RelaisTab[k].nEchec = 0; RelaisTab[k].attente = 0;
    }
    RelaisTab[k].tDemande = millis();
    ok = RelaisTab[k].ok;
    rep = RelaisTab[k].rep;
    uint8_t nE = RelaisTab[k].nEchec;
    xSemaphoreGive(RelaisMutex);
    if (!ok && nE > 0) { // jag : jamais lu et l'appareil ne repond pas : on le dit (au lieu de 202 sans fin)
      AsyncWebServerResponse *r = request->beginResponse(504, "text/plain", "RelaisIP : l'appareil ne repond pas (" + String(nE) + " essai(s))");
      r->addHeader("Cache-Control", "no-store");
      request->send(r);
      return;
    }
    AsyncWebServerResponse *r = request->beginResponse(ok ? 200 : 202, "text/plain", ok ? rep : String(""));
    r->addHeader("Cache-Control", "no-store");
    request->send(r);
  });
}
