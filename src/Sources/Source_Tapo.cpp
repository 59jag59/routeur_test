// ******************************************************************
// * jag : Source de puissance prise Tapo P110 (TP-Link)            *
// * Lecture locale (protocole KLAP) via get_energy_usage           *
// * current_power en milliwatts, month_energy en Wh                *
// * La prise ne mesure que la consommation : puissance >= 0        *
// *                                                                *
// * TacheTapo (coeur 1, faible priorite) interroge chaque prise a  *
// * sa propre periode. LectureTapo, appelee par la tache de mesure *
// * du routeur, ne fait que recopier la derniere mesure recue :    *
// * elle ne bloque jamais.                                         *
// ******************************************************************

#include "Sources/Source_Tapo.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"
#include "Puissance.h"
#include "Communications/Internet.h"
#include "Sources/Tapo/tapo_device.h"
#include "freertos/idf_additions.h" // xTaskCreatePinnedToCoreWithCaps

#define TAPO_ATTENTE_RECONNEXION 30000 // ms entre deux essais de connexion en cas d'echec
#define TAPO_PERIODE_MIN 2             // s
#define TAPO_PERIODE_MAX 3600          // s

struct TapoMesure {     // Partage entre TacheTapo et la tache de mesure (protege par TapoMutex)
  bool valide = false;
  float Pw = 0;
  long EnergieMois = 0;
  unsigned long tMesure = 0; // millis() de la derniere mesure correcte
  bool vi = false;           // tension / courant disponibles (get_emeter_data)
  float V = 0, I = 0;
  String Brute = "";
};

static TapoMesure TapoM[NB_SOURCES_DEVICE_MAX];
static SemaphoreHandle_t TapoMutex = nullptr;
static TaskHandle_t TacheTapoHandle = nullptr;

// Variables utilisees uniquement par TacheTapo
static TapoDevice *TapoDev[NB_SOURCES_DEVICE_MAX] = {nullptr};
static bool TapoPret[NB_SOURCES_DEVICE_MAX] = {false};
static unsigned long TapoDernierEssai[NB_SOURCES_DEVICE_MAX] = {0};
static unsigned long TapoDerniereLecture[NB_SOURCES_DEVICE_MAX] = {0};
static uint8_t TapoEchecs[NB_SOURCES_DEVICE_MAX] = {0};
static bool TapoSansVI[NB_SOURCES_DEVICE_MAX] = {false}; // la prise ne connait pas get_emeter_data
static String TapoCle[NB_SOURCES_DEVICE_MAX]; // IP|user|mdp : refait la connexion si les parametres changent

static unsigned long PeriodeTapoMs(int8_t source)
{
  int p = LaSource[source].TapoPeriode;
  if (p < TAPO_PERIODE_MIN || p > TAPO_PERIODE_MAX)
    p = (p > TAPO_PERIODE_MAX) ? TAPO_PERIODE_MAX : 5;
  return (unsigned long)p * 1000UL;
}

static void TapoPublier(int8_t source, const String &brute, bool ok, float Pw = 0, long EnergieMois = 0, bool vi = false, float V = 0, float I = 0)
{
  xSemaphoreTake(TapoMutex, portMAX_DELAY);
  TapoM[source].Brute = brute;
  if (ok) {
    TapoM[source].valide = true;
    TapoM[source].Pw = Pw;
    TapoM[source].EnergieMois = EnergieMois;
    TapoM[source].tMesure = millis();
    TapoM[source].vi = vi;
    TapoM[source].V = V;
    TapoM[source].I = I;
  }
  xSemaphoreGive(TapoMutex);
}

// Interrogation reseau d'une prise (appelee seulement par TacheTapo)
static void InterrogerTapo(int8_t source)
{
  String ip = IP2String(LaSource[source].IP);
  String user = LaSource[source].User;
  String pwd = LaSource[source].Pwd;
  user.trim();
  if (LaSource[source].IP == 0 || user == "" || pwd == "") {
    TapoPublier(source, "<strong>Tapo : IP, email ou mot de passe manquant</strong>", false);
    return;
  }

  if (TapoDev[source] == nullptr)
    TapoDev[source] = new TapoDevice();

  String cle = ip + "|" + user + "|" + pwd;
  if (cle != TapoCle[source]) { // nouveaux parametres : nouvelle connexion immediate
    TapoCle[source] = cle;
    TapoPret[source] = false;
    TapoDernierEssai[source] = 0;
    TapoEchecs[source] = 0;
    TapoSansVI[source] = false;
  }

  // Connexion (handshake KLAP), refaite si la session est perdue
  if (!TapoPret[source]) {
    unsigned long maintenant = millis();
    if (TapoDernierEssai[source] != 0 && maintenant - TapoDernierEssai[source] < TAPO_ATTENTE_RECONNEXION)
      return;
    TapoDernierEssai[source] = maintenant;
    TapoPret[source] = TapoDev[source]->begin(ip, user, pwd);
    if (!TapoPret[source]) {
      TapoPublier(source, "<strong>Tapo " + ip + " : connexion refusée ou prise injoignable</strong><br>Vérifier l'IP, l'email et le mot de passe du compte Tapo, et activer « Compatibilité tierce » dans l'app Tapo (Moi &gt; Services tiers).", false);
      return;
    }
  }

  String Data = TapoDev[source]->get_energy_usage();
  JsonDocument doc;
  bool ok = (Data != "") && !deserializeJson(doc, Data) && (doc["error_code"] | -1) == 0 && doc["result"]["current_power"].is<float>();
  if (!ok) {
    // Session expiree ou prise injoignable : 1er echec -> reconnexion tout de suite, ensuite toutes les 30 s
    TapoPret[source] = false;
    TapoDernierEssai[source] = (TapoEchecs[source] == 0) ? 0 : millis();
    if (TapoEchecs[source] < 255)
      TapoEchecs[source]++;
    if (TapoEchecs[source] == 1)
      TapoDerniereLecture[source] = 0; // on retente au tour suivant sans attendre la periode
    Data.replace("<", "&lt;");
    TapoPublier(source, "<strong>Tapo " + ip + " : pas de réponse (" + String(TapoEchecs[source]) + ")</strong><br>" + Data, false);
    return;
  }
  TapoEchecs[source] = 0;

  float Pw = doc["result"]["current_power"].as<float>() / 1000.0; // mW -> W
  if (Pw < 0)
    Pw = 0;
  long EnergieMois = doc["result"]["month_energy"] | 0L; // Wh depuis le debut du mois

  // Tension et courant (get_emeter_data), si la prise sait les donner
  bool vi = false;
  float V = 0, I = 0;
  String DataVI = "";
  if (!TapoSansVI[source]) {
    DataVI = TapoDev[source]->get_emeter_data();
    JsonDocument d2;
    if (DataVI != "" && !deserializeJson(d2, DataVI)) {
      if ((d2["error_code"] | -1) == 0 && d2["result"]["voltage_mv"].is<float>()) {
        V = d2["result"]["voltage_mv"].as<float>() / 1000.0; // mV -> V
        I = (d2["result"]["current_ma"] | 0.0f) / 1000.0;   // mA -> A
        vi = (V > 50);
      } else if ((d2["error_code"] | 0) != 0) {
        TapoSansVI[source] = true; // methode inconnue de ce firmware : on ne la redemande plus
      }
    }
  }

  // Page des donnees brutes : entete |*| JSON get_energy_usage [|*| JSON get_emeter_data] (detaille par JS_Brute.js)
  String brute = "<strong>Tapo " + ip + " : " + String(Pw, 1) + " W";
  if (vi)
    brute += " - " + String(V, 1) + " V - " + String(I, 3) + " A";
  brute += "</strong> (lecture toutes les " + String(PeriodeTapoMs(source) / 1000) + " s)|*|" + Data;
  if (DataVI != "")
    brute += "|*|" + DataVI;
  TapoPublier(source, brute, true, Pw, EnergieMois, vi, V, I);
}

static void TacheTapo(void *)
{
  for (;;) {
    for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
      if (LaSource[source].Type != "Tapo") {
        TapoPret[source] = false; // source retiree : on oublie la session
        TapoCle[source] = "";
        continue;
      }
      if (WiFi.status() != WL_CONNECTED)
        continue;
      unsigned long maintenant = millis();
      if (TapoDerniereLecture[source] != 0 && maintenant - TapoDerniereLecture[source] < PeriodeTapoMs(source))
        continue;
      TapoDerniereLecture[source] = maintenant;
      InterrogerTapo(source);
      vTaskDelay(pdMS_TO_TICKS(20));
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

// Appelee par la tache de mesure du routeur (main.cpp) : recopie de la derniere mesure, sans attente reseau
void LectureTapo(int8_t source)
{
  int8_t C0 = source * 3; // Canal de mesures
  PVA_Valide[C0] = false;

  if (TacheTapoHandle == nullptr) {
    TapoMutex = xSemaphoreCreateMutex();
    // Pile de la tache en PSRAM (8 Mo libres) pour garder la RAM interne (rare) au WiFi, TLS, serveur web
    if (xTaskCreatePinnedToCoreWithCaps(TacheTapo, "TacheTapo", 10240, NULL, 1, &TacheTapoHandle, 1, MALLOC_CAP_SPIRAM) != pdPASS)
      xTaskCreatePinnedToCore(TacheTapo, "TacheTapo", 10240, NULL, 1, &TacheTapoHandle, 1); // pas de PSRAM : RAM interne
    return;
  }

  xSemaphoreTake(TapoMutex, portMAX_DELAY);
  TapoMesure m = TapoM[source];
  xSemaphoreGive(TapoMutex);

  if (m.Brute != "") {
    String b = m.Brute;
    int k = b.indexOf("|*|");
    if (k > 0 && m.valide) // age de la mesure affiche dans la page des donnees brutes
      b = b.substring(0, k) + " - reçue il y a " + String((millis() - m.tMesure) / 1000) + " s" + b.substring(k);
    LaSourceVar[source].DataBrute = b;
  }

  // Mesure trop ancienne (prise absente) : on n'entretient plus le canal, il retombe a zero tout seul
  if (!m.valide || millis() - m.tMesure > 2 * PeriodeTapoMs(source) + 10000)
    return;

  PuissanceS_inst[C0] = m.Pw;
  PuissanceI_inst[C0] = 0;
  PVAS_inst[C0] = 0;
  PVAI_inst[C0] = 0;
  if (m.vi) { // tension, courant, puissance apparente et facteur de puissance
    float VA = m.V * m.I;
    Tension[C0] = m.V;
    Intensite[C0] = m.I;
    PVAS_inst[C0] = max(VA, m.Pw);
    PowerFactor[C0] = (VA > 1) ? min(1.0f, m.Pw / VA) : 0;
    PVA_Valide[C0] = true;
  }

  // Compteur de la prise remis a zero chaque mois : CalculEnergieJour gere le retour a zero
  if (m.EnergieMois > 0)
    Energie_Soutiree[C0] = m.EnergieMois;
  Energie_Injectee[C0] = 0;

  Filtre_Puissance(true, C0);
  Puissance_Max(C0);
  AffectationPuissanceAuxActions(C0);
  CalculEnergieJour(C0, true);
}
