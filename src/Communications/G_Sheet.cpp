#include "BlocActions.h"
#include "Communications/OpenMeteo.h"
#include "Communications/comSortie.h"
#include "FS.h"
#include "Heure.h"
#include "LittleFS.h"
#include "Puissance.h"
#include "Temperatures/Temperature.h"
#include "commonFX.h"
#include "config.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>

int G_SheetRepete = 0;
bool G_SheetPuissance = true;
bool G_SheetEnergie = true;
bool G_SheetOuverture = true;
bool G_SheetTemperature = false;
String G_SheetServer = "";
bool EnvoyerHeaderGS = true;

int cptOuT_GS = 0; // Compteur par pas de 30s
void envoyerDonnees_G_Sheet() {
  cptOuT_GS++;
  if (cptOuT_GS >= 2 * G_SheetRepete)
    cptOuT_GS = 0; // Réinitialiser le compteur
  if (G_SheetRepete == 0 || cptOuT_GS != 1)
    return; // Ne pas envoyer si la répétition est désactivée

  // Création de la charge utile JSON
  JsonDocument report;

  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    if (LaSource[source].Type != "") {

      for (int8_t j = 0; j < NB_CANAUX_PAR_SOURCE; j++) {
        if (LaSource[source].CanalVoie[j] >= 0) {
          int8_t canal = source * 3 + j;
          String ij = String(source) + String(j);
          if (G_SheetPuissance) {
            report["Pw" + ij] =
                EnvoyerHeaderGS ? LaSource[source].CanalNom[j] + " (W)" : PuissanceS[canal] - PuissanceI[canal]; // Nom de la puissance W
          }
          if (G_SheetEnergie) {
            report["EwhS" + ij] =
                EnvoyerHeaderGS ? LaSource[source].NomSoutir[j] + " (Wh)" : EnergieJour_Soutiree[canal]; // Nom de l'energie soutirée
            report["EwhI" + ij] =
                EnvoyerHeaderGS ? LaSource[source].NomInject[j] + " (Wh)" : EnergieJour_Injectee[canal]; // Nom de l'energie injectée
          }
        }
      }
    }
  }
  if (G_SheetOuverture) {
    for (int i = 0; i < NbActions; i++) {
      report["Ouvre" + String(i)] = EnvoyerHeaderGS ? BlocsActions[i].Nom + " (%)" : (100 - Retard[i]);
    }
  }
  if (G_SheetTemperature) {
    for (int i = 0; i < CANAUX_TEMPERATURE; i++) {
      if (Source_Temp[i] != "tempNo")
        report["Temp" + String(i)] = EnvoyerHeaderGS ? nomTemperature[i] + " (°C)" : temperature[i];
    }
  }

  EnvoyerHeaderGS = false;
  String jsonPayload;
  serializeJson(report, jsonPayload);
  MyPrintf("Google Sheet Payload JSON : %s\n", jsonPayload.c_str());
  HTTPClient http;

  // Google Apps Script fait une redirection 302 qu'il faut autoriser
  http.begin(G_SheetServer);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(jsonPayload);

  if (httpResponseCode > 0) {

    MyPrintf("Code réponse HTTP : %d\n", httpResponseCode);
  } else {
    MyPrintf("Erreur d'envoi : %d\n", httpResponseCode);
  }
  http.end();
}
void DeSerializeConfGS(String Json) {
  MyPrintf("Déserialisation de la configuration :%s\n", Json.c_str());
  JsonDocument conf;
  DeserializationError error = deserializeJson(conf, Json);
  if (error) {
    MyPrintf("Erreur de parsing G Sheet : %s\n", error.c_str());
    return;
  }

  G_SheetRepete = conf["G_SheetRepete"];
  G_SheetPuissance = conf["G_SheetPuissance"];
  G_SheetEnergie = conf["G_SheetEnergie"];
  G_SheetOuverture = conf["G_SheetOuverture"];
  G_SheetTemperature = conf["G_SheetTemperature"];
  G_SheetServer = conf["G_SheetServer"] | "";
  if (conf["HeaderChange"])
    EnvoyerHeaderGS = true;
}
String SerializeConfigurationGS() {
  JsonDocument conf;
  conf["G_SheetRepete"] = G_SheetRepete;
  conf["G_SheetPuissance"] = G_SheetPuissance;
  conf["G_SheetEnergie"] = G_SheetEnergie;
  conf["G_SheetOuverture"] = G_SheetOuverture;
  conf["G_SheetTemperature"] = G_SheetTemperature;
  conf["G_SheetServer"] = G_SheetServer;

  String Json;
  serializeJson(conf, Json);
  return Json;
}
void SauveG_Sheet() {
  String Json = SerializeConfigurationGS();

  File file = LittleFS.open("/G_SheetConf.json", FILE_WRITE);
  file.print(Json);
  file.close();
  StockMessagef("Fichier G_SheetConf.json enregistré.\n");
}
void LitG_Sheet() {
  File file = LittleFS.open("/G_SheetConf.json", FILE_READ);
  if (!file) {
    MyPrintf("Fichier G_SheetConf.json non présent\n");
    return;
  }

  String Json = file.readString();
  file.close();

  DeSerializeConfGS(Json);

  MyPrintf("Fichier G_SheetConf.json chargé\n");
}
