// ***************
// *  WEB SERVER *
// ***************
#include "Communications/WebSocket.h"
#include "Cartes/carte.h"
#include "Communications/Server.h"
#include "Communications/comSortie.h"
#include "config.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ETH.h>

#include "BlocActions.h"
#include "Communications/Internet.h"
#include "Communications/MQTT.h"
#include "Communications/OpenMeteo.h"
#include "Communications/TempoRTE.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/LEDs.h"
#include "Heure.h"
#include "LittleFS.h"
#include "Puissance.h"
#include "RMS_Externes.h"
#include "Sources/Source_EnphaseEnvoy.h"
#include "Sources/Source_Externe.h"
#include "Sources/Source_HomeWizard.h"
#include "Sources/Source_Linky.h"
#include "Sources/Source_MQTT.h"
#include "Sources/Source_NotDef.h"
#include "Sources/Source_ShellyEm_ProEm.h"
#include "Sources/Source_SmartG.h"
#include "Sources/Source_UxI.h"
#include "Sources/Source_UxIx2.h"
#include "Sources/Source_UxIx3.h"
#include "Stockage.h"
#include "Temperatures/Temperature.h"
#include "commonFX.h"

JsonDocument JsonMonUID();

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {

  if (type == WS_EVT_DATA) {
  }
}
void onWsEventAct(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {

  if (type == WS_EVT_DATA) {
  }
}
void onWsEventBrute(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {

  if (type == WS_EVT_DATA) {
  }
}
void onWsEventTerminal(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {

  if (type == WS_EVT_CONNECT) {
      client->text("Terminal ESP32-S3 connecté\r\n");
      MessageCommandes();
    }

    else if (type == WS_EVT_DATA) {
      AwsFrameInfo *info = (AwsFrameInfo*)arg;

      if (info->final && info->index == 0 &&
          info->len == len &&
          info->opcode == WS_TEXT) {

        // Commande reçue depuis le terminal
        String commande;
        for (size_t i = 0; i < len; i++) {
          commande += (char)data[i];
        }
       WebSocketSerial(commande);
      }
    }
}
//===PAGE MAIN===
void envoyerPuissanceSources() {
  if (ws.count() == 0)
    return; // Si aucun client connecté, on ne fait rien

  JsonDocument val;
  val["MessageType"] = "PuissanceSources";
  val["HeureCourante"] = HeureCourante();
  val["localIP"] = localIP;
  JsonArray arrSourceType = val["sourceType"].to<JsonArray>();
  JsonArray arrSourceData = val["sourceData"].to<JsonArray>();
  JsonArray arrSource = val["source"].to<JsonArray>();
  JsonArray arrCanal = val["canal"].to<JsonArray>();
  JsonArray arrCanalVoie = val["canalVoie"].to<JsonArray>();
  JsonArray arrNbC = val["nbCanal"].to<JsonArray>();
  JsonArray arrPwS = val["PwS"].to<JsonArray>();
  JsonArray arrPwI = val["PwI"].to<JsonArray>();
  JsonArray arrPVAS = val["PVAS"].to<JsonArray>();
  JsonArray arrPVAI = val["PVAI"].to<JsonArray>();
  JsonArray arrPwS_Max = val["PwS_Max"].to<JsonArray>();
  JsonArray arrPwI_Max = val["PwI_Max"].to<JsonArray>();
  JsonArray arrEnJS = val["EnJS"].to<JsonArray>(); // Energie Jour
  JsonArray arrEnJI = val["EnJI"].to<JsonArray>();
  JsonArray arrEnTS = val["EnTS"].to<JsonArray>(); // Energie totale
  JsonArray arrEnTI = val["EnTI"].to<JsonArray>();
  JsonArray arrU = val["U"].to<JsonArray>(); // jag : tension et courant par canal (0 si inconnus)
  JsonArray arrI = val["I"].to<JsonArray>();
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    if (LaSource[source].Type != "") {
      arrSourceType.add(LaSource[source].Type);
      arrSourceData.add(LaSource[source].Data);
    }
    int8_t nbCanal = 0;
    for (int8_t canalNum = 0; canalNum < NB_CANAUX_PAR_SOURCE; canalNum++) {
      if (LaSource[source].CanalVoie[canalNum] >= 0) {
        arrSource.add(source);
        arrCanal.add(canalNum);
        arrCanalVoie.add(LaSource[source].CanalVoie[canalNum]);
        nbCanal++;
        int8_t canal = source * 3 + canalNum;
        arrPwS.add(PuissanceS[canal]);
        arrPwI.add(PuissanceI[canal]);
        arrPVAS.add(PVAS[canal]);
        arrPVAI.add(PVAI[canal]);
        arrPwS_Max.add(PuissanceS_Max[canal]);
        arrPwI_Max.add(PuissanceI_Max[canal]);
        arrEnJS.add(EnergieJour_Soutiree[canal]); // Energie Jour
        arrEnJI.add(EnergieJour_Injectee[canal]);
        arrEnTS.add(Energie_Soutiree[canal]); // Energie totale
        arrEnTI.add(Energie_Injectee[canal]);
        arrU.add(Tension[canal]);
        arrI.add(Intensite[canal]);
      }
    }
    if (nbCanal > 0) {
      arrNbC.add(nbCanal);
    }
  }

  // On rajoute état des Actions
  JsonObject valActions = val["lesActions"].to<JsonObject>();
  JsonArray arrOuverture = valActions["ouverture"].to<JsonArray>();
  JsonArray arrHequiv = valActions["Hequiv"].to<JsonArray>();
  JsonArray arrNom = valActions["nom"].to<JsonArray>();
  JsonArray arrOnOff = valActions["tOnOff"].to<JsonArray>();
  for (int i = 0; i < NbActions; i++) {
    arrOuverture.add(100 - Retard[i]);
    arrHequiv.add(BlocsActions[i].Hequiv);
    arrNom.add(BlocsActions[i].Nom);
    arrOnOff.add(BlocsActions[i].tOnOff);
  }

  String json;
  serializeJson(val, json);
  ws.textAll(json);
}

void envoyerDonneesLentes() {

  if (ws.count() == 0)
    return; // Si aucun client connecté, on ne fait rien

  JsonDocument val;
  val["MessageType"] = "DonnéesLentes";
  val["HeureCourante"] = HeureCourante();
  val["localIP"] = localIP;
  val["UID"] = JsonMonUID();

  JsonArray arrTemperature = val["Temperatures"].to<JsonArray>();
  JsonArray arrTemperatureNom = val["TemperaturesNoms"].to<JsonArray>();
  for (int c = 0; c < 4; c++) {
    arrTemperature.add(temperature[c]);
    arrTemperatureNom.add(nomTemperature[c]);
  }
  val["LTARF"] = LTARF;
  String Tlendemain = "";
  if (STGEt == "4")
    Tlendemain = "BLEU";
  else if (STGEt == "8")
    Tlendemain = "BLANC";
  else if (STGEt == "C")
    Tlendemain = "ROUGE";
  val["TempoLendemain"] = Tlendemain;
  val["Soleil"] = JsonSoleil();
  // jag : adresses du routeur pour le dashboard
  if (ESP32_Type >= CARTE_ETHERNET) {
    val["IPv4"] = ETH.localIP().toString();
    val["IPv6local"] = ETH.linkLocalIPv6().toString();
    val["IPv6global"] = ETH.globalIPv6().toString();
  } else {
    val["IPv4"] = WiFi.localIP().toString();
    val["IPv6local"] = WiFi.linkLocalIPv6().toString();
    val["IPv6global"] = WiFi.globalIPv6().toString();
    val["RSSI"] = WiFi.RSSI();
  }
  // jag : infos ESP32 pour le dashboard (cles Esp_*)
  JsonObject E = val["Esp"].to<JsonObject>();
  E["Uptime_h"] = float(T_On_seconde) / 3600.0;                                   // duree de fonctionnement (h)
  E["Type"] = String(ESP.getChipModel()) + " rev." + String(ESP.getChipRevision()); // ex. ESP32-S3 rev.0
  E["CpuMHz"] = ESP.getCpuFreqMHz();
  E["HeapFree"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);                   // RAM interne libre (octets)
  E["HeapMin"] = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);            // minimum depuis le demarrage
  E["PsramFree"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  E["TempPuce"] = temperatureRead();                                              // capteur interne de la puce (C)
  E["Version"] = Version;
  E["Hostname"] = hostname;
  if (ESP32_Type >= CARTE_ETHERNET) {
    E["Mac"] = ETH.macAddress();
    E["Gateway"] = ETH.gatewayIP().toString();
  } else {
    E["Mac"] = WiFi.macAddress();
    E["Gateway"] = WiFi.gatewayIP().toString();
    E["SSID"] = ssid;
  }
  String json;
  serializeJson(val, json);
  ws.textAll(json);
}
JsonDocument JsonMonUID() {
  if (ESP32_Type >= CARTE_ETHERNET) {
    monUID = ETH.macAddress();
  } else {
    monUID = WiFi.macAddress();
  }
  JsonDocument jUID;
  jUID["UID"] = monUID;
  jUID["Nom"] = nomRouteur;
  jUID["Type"] = "RMS-S3";
  return jUID;
}

// ===PAGES ACTION===
void envoyerSortiesBlocs() {
  if (wsAct.count() == 0)
    return; // Si aucun client connecté, on ne fait rien

  JsonDocument val;
  val["MessageType"] = "SortieBlocs";
  val["HeureCourante"] = HeureCourante();
  val["NbBlocs"] = NbBlocs;
  JsonArray arrSortieBin = val["SortieBin"].to<JsonArray>();
  JsonArray arrSortieNum0 = val["SortieNum0"].to<JsonArray>();
  JsonArray arrSortieNum1 = val["SortieNum1"].to<JsonArray>();
  JsonArray arrSortieValide = val["SortieValide"].to<JsonArray>();
  for (int c = 0; c < NbBlocs; c++) {
    arrSortieBin.add(SortieBin[c]);
    arrSortieNum0.add(SortieNum0[c]);
    arrSortieNum1.add(SortieNum1[c]);
    arrSortieValide.add(SortieValide[c]);
  }
  JsonArray arrP = val["P"].to<JsonArray>();
  JsonArray arrI = val["I"].to<JsonArray>();
  JsonArray arrD = val["D"].to<JsonArray>();
  JsonArray arrNumBloc = val["NumBloc"].to<JsonArray>();
  JsonArray arrLastErrorPw = val["LastErrorPw"].to<JsonArray>();
  // Valeurs en cours suite à Modif par MQTT
  JsonArray arrSeuilON = val["SeuilPW_On"].to<JsonArray>();
  JsonArray arrSeuilOFF = val["SeuilPW_Off"].to<JsonArray>();
  JsonArray arrRegulation = val["Regulation"].to<JsonArray>();
  JsonArray arrOuvreMax = val["OuvreMax"].to<JsonArray>();
  JsonArray arrOuvreForce = val["OuvreForce"].to<JsonArray>();

  for (int i = 0; i < NbActions; i++) {
    arrP.add(BlocsActions[i].P);
    arrI.add(BlocsActions[i].I);
    arrD.add(BlocsActions[i].D);
    arrLastErrorPw.add(LastErrorPw[i]);
    arrNumBloc.add(BlocsActions[i].NumBloc);
    arrSeuilON.add(BlocsActions[i].SeuilPW_On);
    arrSeuilOFF.add(BlocsActions[i].SeuilPW_Off);
    arrRegulation.add(BlocsActions[i].Regulation);
    arrOuvreMax.add(BlocsActions[i].OuvreMax);
    arrOuvreForce.add(BlocsActions[i].OuvreForce);
  }
  String json;
  serializeJson(val, json);
  wsAct.textAll(json);
}

// Websocket page Brute
void envoyerBruteMessages() {

  if (wsBrute.count() == 0)
    return; // Si aucun client connecté, on ne fait rien
  JsonDocument val;
  val["MessageType"] = "BruteMessages";
  val["HeureCourante"] = HeureCourante();
  

  const int TAILLE = 2048;
  const int MAX_LIGNE = 256;

  char ligne[MAX_LIGNE];
  int nbCaracteres = 0;
  int numLigne = 0;

  val["Message"].clear();
  int idx = (idxMessageBrute + TAILLE - 1200) % TAILLE;
  // Parcours chronologique du buffer circulaire
  bool bufferStart = false;
  for (int i = 0; i < 1200; i++) {

    char c = MessageBrute[idx];
    idx = (idx + 1) % TAILLE;

    if (c == '\n' || c == '\0') {

      ligne[nbCaracteres] = '\0';
      if (nbCaracteres > 1 && bufferStart) {
        val["Message"][numLigne++] = ligne;
      }
      bufferStart = true;
      nbCaracteres = 0;
    } else if (nbCaracteres < MAX_LIGNE - 1) {
      ligne[nbCaracteres++] = c;
    }
  }

  // Dernière ligne si le buffer ne termine pas par \n
  if (nbCaracteres > 1) {
    ligne[nbCaracteres] = '\0';
    val["Message"][numLigne++] = ligne;
  }

  String json;
  serializeJson(val, json);
  wsBrute.textAll(json);
}
void envoyerBruteSources() {
  JsonDocument doc;
  doc["MessageType"] = "BruteSources";
  doc["HeureCourante"] = HeureCourante();
  JsonArray numSource = doc["numSource"].to<JsonArray>();
  JsonArray arrType = doc["Type"].to<JsonArray>();
  JsonArray arrData = doc["Data"].to<JsonArray>();
  JsonArray arrDataBrute = doc["DataBrute"].to<JsonArray>();

  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    if (LaSource[source].CanalVoie[0] >= 0) {
      numSource.add(source);
      arrType.add(LaSource[source].Type);
      arrData.add(LaSource[source].Data);
      arrDataBrute.add(LaSourceVar[source].DataBrute);
    }
  }
  String S;
  serializeJson(doc, S);
  S.replace("\x1C", "\\u001c"); // FS : ASCII 28
  S.replace("\x1D", "\\u001d"); // GS : ASCII 29
  S.replace("\x1E", "\\u001e"); // RS : ASCII 30

  wsBrute.textAll(S);
}

void envoyerBrutesESP32() {
  IT10ms = 0;
  IT10ms_in = 0;

  JsonDocument D;
  D["MessageType"] = "BruteESP32";
  D["HeureCourante"] = HeureCourante();
  float H = float(T_On_seconde) / 3600.0;
  D["Heure"] = HeureCourante();
  D["T_On"] = H;
  D["ESP32_Type"] = ESP32_Type;
  D["hostname"] = hostname;
  D["EtatSources"] = EtatSources;

  if (ESP32_Type >= CARTE_ETHERNET) {
    D["IPv4"] = ETH.localIP().toString();
    D["Mac"] = ETH.macAddress();
    D["gateway"] = ETH.gatewayIP().toString();
    D["masque"] = ETH.subnetMask().toString();
    D["IPv6local"] = ETH.linkLocalIPv6().toString(); // jag
    D["IPv6global"] = ETH.globalIPv6().toString();

  } else {
    D["RSSI"] = WiFi.RSSI();
    D["BSSID"] = WiFi.BSSIDstr();
    D["Mac"] = WiFi.macAddress();
    D["IPv4"] = WiFi.localIP().toString();
    D["gateway"] = WiFi.gatewayIP().toString();
    D["masque"] = WiFi.subnetMask().toString();
    D["IPv6local"] = WiFi.linkLocalIPv6().toString(); // jag
    D["IPv6global"] = WiFi.globalIPv6().toString();
    D["ssid"] = ssid;
  }

  D["coeur0"] = String(int(previousTimeRMSMin)) + ", " + String(int(previousTimeRMSMoy)) + ", " + String(int(previousTimeRMSMax));
  D["coeur1"] = String(int(previousLoopMin)) + ", " + String(int(previousLoopMoy)) + ", " + String(int(previousLoopMax));
  D["RAMfree"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  D["RAMbloc"] = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  D["PSRAMfree"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  D["PSRAMbloc"] = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  // Mémoire Flash/LittleFS

  D["FileTotal"] = LittleFS.totalBytes(); // Espace total
  D["FileUsed"] = LittleFS.usedBytes();   // Espace utilisé
  delay(15);                              // Comptage interruptions
  if (IT10ms_in > 0) {
    D["IT_triac"] = String(IT10ms_in) + "/" + String(IT10ms);
  } else {
    D["IT_triac"] = "Pas de Triac";
  }
  if (ITmode > 0) {
    D["IT_Mode"] = "Secteur";
  } else {
    D["IT_Mode"] = "Horloge ESP";
  }
  D["Nbr_DS18B20"] = Nbr_DS18B20;
  D["AllTemp"] = AllTemp;

  int j = 0;
  for (int i = 0; i < NB_MACHINE_MAX; i++) {
    if (Machine[i].IP > 0 && Machine[i].IP != localIP) {
      D["MachineNom"][j] = Machine[i].nom + " (" + IP2String(Machine[i].IP) + ") ";
      D["MachineNote"][j] = String(Machine[i].Note) + "/" + String(Machine[i].NbCx);
      D["MachineTreponse"][j] = Machine[i].Treponse;
      j++;
    }
  }
  String Json;
  serializeJson(D, Json);
  wsBrute.textAll(Json);
}

// WEBSOCKEt pour simuler un Telnet


void TerminalPrint(const char *message) {
  if (wsTerminal.count() > 0) {
    wsTerminal.textAll(message);
  }
}

void TerminalPrint(String message) {
  TerminalPrint(message.c_str());
}
