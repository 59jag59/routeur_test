

#include "Communications/Internet.h"
#include "Cartes/carte.h"
#include "Communications/comSortie.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/LEDs.h"
#include "Ecrans/pagesEcran/WiFiList.h"
#include "Heure.h"
#include "RMS_Externes.h"
#include "Stockage.h"
#include "commonFX.h"
#include "config.h"
#include "esp_sntp.h"
#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <ETH.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_wps.h>

// WIFI
int WIFIbug = 0;
int16_t ComSurv = 6; // Timeout sans Wifi par pas de 30s
byte WifiSleep = 1;

String Liste_AP = "";
uint8_t bestBSSID[6]; // Meilleur en dBm adresse MAC
unsigned long Gateway = 0;
unsigned long masque = 4294967040;
unsigned long dns = 0;
// VARIABLES
const char *ap_default_ssid;       // Mode Access point  IP: 192.168.4.1
const char *ap_default_psk = NULL; // Pas de mot de passe en AP,

unsigned long String2IP(String S);
String Format_WiFi(int num, const String &nom, int niveau, const String &MAC, int channel);
bool Liste_WIFI();

/*** WPS Configurations ***/                                         //
#define ESP_WPS_MODE WPS_TYPE_PBC                                    //
esp_wps_config_t wps_config = WPS_CONFIG_INIT_DEFAULT(ESP_WPS_MODE); //
bool isGOT_IP = false;

volatile bool eth_connected = false; // volatile pour permettre à                                                             //

void wpsStop() {                                                                              //
  esp_err_t err = esp_wifi_wps_disable();                                                     //
  if (err != ESP_OK) {                                                                        //
    SeriePrintln("WPS Disable Failed: " + String(err, HEX) + "h -> " + esp_err_to_name(err)); //
  } //
} //

// Evènements WPS/WiFi                                                                                //
void WiFiEvent(WiFiEvent_t event) {
  //
  switch (event) {                                                 //
  case ARDUINO_EVENT_WIFI_STA_START:                               //
    SeriePrintln("WiFi Démarré en Mode Station. ");                //
    break;                                                         //
  case ARDUINO_EVENT_WIFI_STA_GOT_IP:                              //
    SeriePrintln("\rWiFi : " + String(WiFi.SSID()) + " connecté"); //
    ssid = (WiFi.SSID());                                          // Récup ssid                                                             //
    SeriePrintln("Récupération IP de " + hostname + " -> " + (WiFi.localIP().toString())); //
    SeriePrintln("Récupération password -> " + String(WiFi.psk()));                        //
    password = (WiFi.psk());                         // Récup password                                                      //
    isGOT_IP = true; /*IP reçue*/                    //
    break;                                           //
  case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:          //
    MyPrintf("Déconnecté. Redémarrage WiFi...\n"); //

    WiFi.disconnect(); // Forçage reconnexion normale                                               //
    delay(2000);
    Ecran_Loop();     //
    WiFi.reconnect(); //
    delay(100);       //
    isGOT_IP = false;
    WIFIbug++;
    if (WIFIbug > 40) { // Timeout sans WIFI Reset
      MyPrintf("Redémarrage pour problème WIFI...\n"); //
      delay(5000);
      ESP.restart();
    } // Réinitialiser l'événement si déconnecté

    break;                                                                          //
  case ARDUINO_EVENT_WPS_ER_SUCCESS:                                                //
    SeriePrintln("WPS réussi! Stop WPS et connexion vers: " + String(WiFi.SSID())); //
    wpsStop();                                         // Must disable WPS before connecting                                                //
    WiFi.enableIPv6(true);                             // jag IPv6
    WiFi.begin();                                      // Connect using credentials from WPS                                             //
    break;                                             //
  case ARDUINO_EVENT_WIFI_STA_CONNECTED:               //
    MyPrintf("\nWiFi Reconnecté en Mode Station\n"); //
    break;
  case ARDUINO_EVENT_ETH_START:
    MyPrintf("ETH Started\n");
    // set eth hostname here
    ETH.setHostname(hostname.c_str());
    break;
  case ARDUINO_EVENT_ETH_CONNECTED:
    MyPrintf("ETH Connected\n");
    break;
  case ARDUINO_EVENT_ETH_GOT_IP:
    MyPrintf("ETH MAC: %s, IPv4: %s\n", ETH.macAddress().c_str(), ETH.localIP().toString().c_str());
    localIP = String2IP(ETH.localIP().toString());
    if (ETH.fullDuplex()) {
      SeriePrint(", FULL_DUPLEX");
    }
    SeriePrint(", ");
    SeriePrint(String(ETH.linkSpeed()));
    SeriePrintln("Mbps");
    eth_connected = true;
    break;
  case ARDUINO_EVENT_ETH_DISCONNECTED:
    MyPrintf("ETH Disconnected\n");
    eth_connected = false;
    break;
  case ARDUINO_EVENT_ETH_STOP:
    MyPrintf("ETH Stopped\n");
    eth_connected = false;
    break; //
  default: //
    break; //
  } //
}


// ***********************************
// INIT INTERNET
// Configure adresses WIFI ou Ethernet
// ***************************
void Init_Internet() {

  IP2String(localIP);
  // Set youRMS_IP[0]c IP address
  IPAddress local_IP(arrIP[3], arrIP[2], arrIP[1], arrIP[0]);
  MyPrintf("Adresse IP en mémoire : %s\n", local_IP.toString().c_str());

  Ecran_Loop();
  // Set your Gateway IP address
  IP2String(Gateway);
  IPAddress gateway(arrIP[3], arrIP[2], arrIP[1], arrIP[0]);
  // Set your masque/subnet IP address
  IP2String(masque);
  IPAddress subnet(arrIP[3], arrIP[2], arrIP[1], arrIP[0]);
  // Set your DNS IP address
  IP2String(dns);
  IPAddress primaryDNS(arrIP[3], arrIP[2], arrIP[1], arrIP[0]); // optional
  IPAddress secondaryDNS(8, 8, 4, 4);
  if (hostname == "") {
    hostname = String(HOSTNAME);
    uint32_t chipId = 0;
    for (int i = 0; i < 17; i = i + 8) {
      chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
    }
    hostname += String(chipId); // Add chip ID to hostname
  }
  MyPrintf("Hostname : %s\n", hostname.c_str());
  WiFi.hostname(hostname);
  WiFi.onEvent(WiFiEvent);
  bool bestWifi = false;
  if (ESP32_Type == CARTE_ETHERNET) { // Ethernet (avant Horloge)
    MyPrintf("Lancement de la liaison Ethernet\n");
   
    Ecran_Loop();

    // Reset matériel du W5500
    pinMode(ETH_RST_PIN, OUTPUT);

    digitalWrite(ETH_RST_PIN, LOW);
    delay(200);

    digitalWrite(ETH_RST_PIN, HIGH);
    delay(500);

    ETH.enableIPv6(true); // jag : adresses IPv6 (lien local + globale du routeur internet)
    if (!ETH.begin(ETH_PHY_W5500, 1, ETH_CS_PIN, ETH_INT_PIN, ETH_RST_PIN, SPI3_HOST, ETH_SCLK_PIN, ETH_MISO_PIN, ETH_MOSI_PIN)) {
      MyPrintf("ETH start Failed!\n");
      
    }
    MyPrintf("Starting Ethernet...\n");
    

    while (!eth_connected) {
      MyPrintf("Wait for network connect ...\n");
      delay(500);
      MyPrintf("Câble ethernet : %s\n", ETH.linkUp() == 1 ? "Connecté" : "Déconnecté");
      delay(500);
    }

    MyPrintf("Connected !\n");
    MyPrintf("IP: %s\n", ETH.localIP().toString().c_str());
    StockMessagef("Adresse IP Ethernet fixe : %s\n", ETH.localIP().toString().c_str());
    localIP = String2IP(ETH.localIP().toString());

  } else { // ESP32 en WIFI
    MyPrintf("Lancement du Wifi\n");
    // Liste Wifi à faire avant connexion à un AP. Necessaire depuis biblio ESP32 3.0.1
    WiFi.mode(WIFI_STA);
    WiFi.enableIPv6(true); // jag : adresses IPv6 (lien local + globale du routeur internet)
    WiFi.disconnect();
    WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
    bestWifi = Liste_WIFI();
    MyPrintf("Version : %s\n", Version.c_str());
    LireSerial();
    ap_default_ssid = (const char *)hostname.c_str();
    // Check WiFi connection
    // ... check mode
    if (WiFi.getMode() != WIFI_STA) {
      WiFi.mode(WIFI_STA);
      delay(10);
    }
  }
  DefFuseauHoraire();

  // WIFI
  if (ESP32_Type != CARTE_ETHERNET) {
    if (ModeReseau < 2) {
      MyPrintf("ssid: %s\n", ssid.c_str());
      MyPrintf("password: %s\n", password.c_str());
      if (ssid.length() > 0) {
        if (dhcpOn == 0) {
          if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
            MyPrintf("WIFI STA Failed to configure\n");
          }
        }
        StockMessagef("Wifi Begin : %s\n", ssid.c_str());
        if (bestWifi) {
          WiFi.begin(ssid.c_str(), password.c_str(), 0, bestBSSID); // Connexion forcée au BSSID choisi
        } else {
          WiFi.begin(ssid.c_str(), password.c_str());
        }

        WiFi.setSleep(WifiSleep);
        while (WiFi.status() != WL_CONNECTED && (millis() - startMillis < 40000)) { // Attente connexion au Wifi
          MyPrintf(".");
          Ecran_Loop();
          Gestion_LEDs();
          MyPrintf("%d", WiFi.status());
          LireSerial();
          delay(300);
        }
        MyPrintf("\n");
      }
    }
    if (WiFi.status() == WL_CONNECTED && ModeReseau < 2) {
      // RMS_IP[0] = String2IP(WiFi.localIP().toString());
      localIP = String2IP(WiFi.localIP().toString());
      Machine[0].IP = localIP;
      StockMessagef("🛜 Connecté par WiFi, addresse IP : %s or <a href='http://%s.local' >%s.local</a>\n", WiFi.localIP().toString().c_str(), hostname.c_str(), hostname.c_str());
    } else {

      /*** WPS SETUP ***/                                   //
      if (WiFi.scanNetworks() != 0 && WiFi.RSSI(0) > -83) { // WPS inutile si aucun signal WiFi > -83dBm //
        WiFi.disconnect(false, true);                       // RAZ config. //
        delay(100);                                         //
        WiFi.mode(WIFI_AP_STA);                             //
        delay(10);                                          //
        MyPrintf("Tentative de connexion via WPS...\n");
        Ecran_Loop();                                                  //                                                                       //
        delay(10);                                                     //
        esp_wifi_wps_enable(&wps_config);                              //
        esp_wifi_wps_start(0);                                         //
        startMillis = millis();                                        //
        while (isGOT_IP != true && (millis() - startMillis < 20000)) { // Attente évènement "GOT_IP" pour récupération: ssid, password et IP //
          Gestion_LEDs();                                              //
          delay(300);                                                  //
        } //
        if (WiFi.status() == WL_CONNECTED && ModeReseau < 2) { // Remplacement de RMS_IP[0] par localIP
          localIP = String2IP(WiFi.localIP().toString());      //
          Machine[0].IP = localIP;                             //
          // Go into software AP and STA modes. //
          StockMessagef("🛜 Connecté par WiFi et WPS, IP : %s nom d'hôte : <a href='http://%s.local'>%s.local</a> Copiez/collez le nom d'hôte dans votre navigateur. ESP32 en mode AP et STA.\n",
                        WiFi.localIP().toString().c_str(), hostname.c_str(), hostname.c_str());
          MyPrintf("Entrée en mode AP pour enregistrer et lancer le RMS\n");
          Ecran_Loop();
          LireSerial();                                 //
          WiFi.softAP(ap_default_ssid, ap_default_psk); // on entre en mode AP pour enregistrer et lancer le RMS //
        } else {                                        //
          StockMessagef("😩 Echec de connexion WiFi via WPS. ESP32 en mode AP et STA.\n");
          // Go into software AP and STA modes. //
          LireSerial();                                 //
          WiFi.softAP(ap_default_ssid, ap_default_psk); //
          infoSerie();
          MyPrintf("ESP32 en mode AP et STA\n");
          Ecran_Loop(); //
        } //
      } else {
        StockMessagef("😧 Pas de connexion WIFI. ESP32 en mode AP et STA.\n");
        // Go into software AP and STA modes.
        // WiFi.disconnect();
        delay(100);
        WiFi.mode(WIFI_AP_STA);
        delay(10);
        LireSerial();
        Ecran_Loop();
        WiFi.softAP(ap_default_ssid, ap_default_psk);
        infoSerie();
      }
      WiFi.scanDelete(); //
    }
  }
}

bool Liste_WIFI() { // Doit être fait avant toute connection WIFI depuis biblio ESP32 3.0.1
  int bestNetworkDb = -1000;
  bool bestFound = false;
  WIFIbug = 0;
  ResetWatchDog();
  int n = 0;
  // WiFi.disconnect();
  delay(100);
  MyPrintf("Scan start\n");
  // WiFi.scanNetworks will return the number of networks found.
  n = WiFi.scanNetworks();
  MyPrintf("Scan done\n");
  Liste_AP = "";
  if (n <= 0) {
    MyPrintf("Pas de réseau Wifi trouvé\n");
  } else {
    MyPrintf("%d réseaux trouvés\n", n);
    MyPrintf("|Nr|          SSID              |   RSSI  |       MAC       | Channel |\n");
    for (int i = 0; i < n; ++i) {
      // Print SSID and RSSI for each network found
      MyPrintf("%s\n", Format_WiFi(i + 1, WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.BSSIDstr(i), WiFi.channel(i)).c_str());
      Liste_AP += WiFi.SSID(i).c_str() + RS + String(WiFi.RSSI(i)) + RS + WiFi.BSSIDstr(i).c_str() + RS + String(WiFi.channel(i)) + GS;
      if (WiFi.SSID(i) == ssid) {
        if (WiFi.RSSI(i) > bestNetworkDb) {
          bestNetworkDb = WiFi.RSSI(i);
          memcpy(bestBSSID, WiFi.BSSID(i), 6);
          bestFound = true;
        }
      }
    }
  }
  WiFi.scanDelete();
  return bestFound;
}
String Format_WiFi(int num, const String &nom, int niveau, const String &MAC, int channel) { // A REFAIRE
  char value[100];
  sprintf(value, "|%2d|%-28s|%4d dBm |%-16s|%9d|", num, nom.c_str(), niveau, MAC.c_str(), channel);
  return String(value);
}

// IP
byte arrIP[4];
String IP2String(unsigned long IP) {
  byte arr[4];
  arr[0] = IP & 0xFF;           // 0x78
  arr[1] = (IP >> 8) & 0xFF;    // 0x56
  arr[2] = (IP >> 16) & 0xFF;   // 0x34
  arr[3] = (IP >> 24) & 0xFF;   // 0x12
  for (int i = 0; i < 4; i++) { // Pour eviter corruption données entre coeur 0 et coeur1 (arr en variable local)
    arrIP[i] = arr[i];          // Pour le WIFI au setup
  }
  return String(arr[3]) + "." + String(arr[2]) + "." + String(arr[1]) + "." + String(arr[0]);
}
unsigned long String2IP(String S) {
  unsigned long IP = 0;
  for (int i = 0; i < 3; i++) {
    int p = S.indexOf(".");
    String s = S.substring(0, p);
    S = S.substring(p + 1);
    IP += s.toInt();
    IP = IP * 256;
  }
  IP += S.toInt();
  return IP;
}
// *************************
// * Appel Serveur Externe *
//**************************
// retourne le contenu d'une interrogation htpp // chaine vide si problem
// pour les cas https et POST [Enphase & RTE], c'est geré localement avec l'ajout de headers necessaire
// pour les cas sans utilisation du retour c'est geré en local
// url commence par http
// IdxM = x pour la mesure de qualité échange entre ESP ou autre IP , -1 si pas de notation [incremente de +1 RMS_NbCx lors de la tentatative,
// increment de +1 RMS_Note si réussite ou -1 si echec / limite le compteur a 100 ]
String httpGetPayload(String url, int IdxM = -1) {
  if (IdxM > 0) {
    if (Machine[IdxM].NbCx < 100) {
      Machine[IdxM].NbCx++; // + 1 tentative de connexion
    } else {
      Machine[IdxM].NbCx = 2; // remet les compteurs au debut
      Machine[IdxM].Note = 1;
    }
  }
  String reponse = "";
  unsigned long startTime = millis();
  WiFiClient client;
  HTTPClient http;
  if (http.begin(client, url.c_str())) {
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) { // negatif si echec
      reponse = http.getString();
    } else { // echec
      if (IdxM > 0 && Machine[IdxM].Note > 0)
        Machine[IdxM].Note--; // echec, on décremente la note

      reponse = "";
    }
  } else { // echec
    StockMessagef("Connection failed to : %s\n", url.c_str());
    if (IdxM > 0 && Machine[IdxM].Note > 0)
      Machine[IdxM].Note--; // echec, on décremente la note

    reponse = "";
  }
  client.stop(); // on arret même si echec
  http.end();    // on termine même si echec
  // reponse.trim();  // supprime espaces et caracteres de controle en debut et fin
  // log_i("Result for %s\n|%s|", url.c_str(), reponse.c_str());
  if (IdxM > 0)
    Machine[IdxM].Treponse = millis() - startTime;
  if (reponse != "" && IdxM > 0 && Machine[IdxM].Note < 100)
    Machine[IdxM].Note++; // + 1 point pour la note
  return reponse;
}

Reseau Machine[NB_MACHINE_MAX];

void Init_Machines() {
  for (int8_t i = 0; i < NB_MACHINE_MAX; i++) {
    Machine[i].nom = "";
    Machine[i].IP = 0;
    Machine[i].NbCx = 0;
    Machine[i].Note = 0;
    Machine[i].RMS = false;
    Machine[i].Treponse = 0;
  }
}
int8_t Idx_Machine(unsigned long ip) {
  for (int8_t i = 0; i < NB_MACHINE_MAX; i++) {
    if (Machine[i].IP == ip) {
      return i;
    }
    if (Machine[i].IP == 0) {
      Machine[i].IP = ip;
      return i;
    }
  }
  return -1; // N'arrive jamais
}