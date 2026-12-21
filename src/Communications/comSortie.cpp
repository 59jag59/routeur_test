#include "Communications/comSortie.h"
#include "BlocActions.h"
#include "Cartes/carte.h"
#include "Cartes/oscillo.h"
#include "Communications/WebSocket.h"
#include "Communications/WebSocket.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/LEDs.h"
#include "Ecrans/pagesEcran/Messages.h"
#include "FS.h"
#include "LittleFS.h"
#include "Puissance.h"
#include "Stockage.h"
#include "commonFX.h"
#include "config.h"
#include <Arduino.h>
#include <HardwareSerial.h>
#include <WiFi.h>

byte pSerial1 = 0, pSerial2 = 0; // Choix Pin port serie
int8_t RXD1 = -1, TXD1 = -1;     // Port serie1
int8_t RXD2 = -1, TXD2 = -1;     // Port serie2
static int8_t RX1_[] = {-1, 18};
static int8_t TX1_[] = {-1, 17};
static int8_t RX2_[] = {-1, 6};
static int8_t TX2_[] = {-1, 7};
static String SerialIn = "";
static String LastCommande = "";
static int idxLigne = 0;
static bool dispPw = false;
static bool dispAct = false;

// Prototypes
void DecodeSerial();
void MessageCommandes();

// === Serveur Telnet ===
WiFiServer telnetServer(23); // Port Telnet 23
static WiFiClient telnetClient;

void InitGpioSerial() {
  if (pSerial1 > 0) {
    RXD1 = RX1_[pSerial1]; // Port serie 1
    TXD1 = TX1_[pSerial1];
    Serial1.setRxBufferSize(SER_BUF_SIZE);
  }
  if (pSerial2 > 0) {
    RXD2 = RX2_[pSerial2]; // Port serie 2
    TXD2 = TX2_[pSerial2];
    Serial2.setRxBufferSize(SER_BUF_SIZE);
  }
}

void infoSerie() {
  MyPrintf("Access Point Mode : %s\n", hostname.c_str());
  MyPrintf("IP address: %s\n", WiFi.softAPIP().toString().c_str());
  MyPrintf("\nPar le port série vous pouvez définir le WIFI à utiliser par l'ESP32 en tapant les 3 commandes ci-dessous en remplaçant xxx par la "
           "bonne valeur :\n");
  MyPrintf("ssid:xxx\n");
  MyPrintf("password:xxx\n");
  MyPrintf("restart\n");
}

// PORT SERIE ou TELNET
void LireSerial(void) {
  int inbyte;
  // Port Serie USB/CDC
  while (Serial.available() > 0) {
    inbyte = Serial.read();
    if ((inbyte == 10) || (inbyte == 13)) {
      DecodeSerial();
    } else {
      Serial.print(char(inbyte));
      SerialIn += String(char(inbyte));
    }
  }
  // Port Serie0
  while (Serial0.available() > 0) {
    inbyte = Serial0.read();
    if ((inbyte == 10) || (inbyte == 13)) {
      DecodeSerial();
    } else {
      Serial0.print(char(inbyte));
      SerialIn += String(char(inbyte));
    }
  }
  // Telnet
  if (telnetClient && telnetClient.connected() && telnetClient.available()) {
    char c = telnetClient.read(); // Lire caractère
    if (c == '\n' || c == '\r') { // Fin de ligne → commande complète
      DecodeSerial();
    } else {
      SerialIn += c; // Ajouter caractère au buffer
    }
  }
}
void DecodeSerial() {
  String sw;
  String valeur = "";
  String Before = "";
  String After = "";
  int p;
  SerialIn.trim();
  if (SerialIn == "M")
    SerialIn = LastCommande;
  LastCommande = SerialIn;
  bool decode = false;

  p = SerialIn.indexOf(":");
  if (p > 0) {
    sw = SerialIn.substring(0, p + 1);
    valeur = SerialIn.substring(p + 1);
    sw.trim();
    valeur.trim();
  } else {
    sw = SerialIn;
  }

  if (sw.indexOf("restart") >= 0) {
    MyPrintf(">>%s\n", SerialIn.c_str());
    decode = true;
    ReseT(" par liaison série");
  }
  if (sw.indexOf("ssid:") >= 0) {
    ssid = valeur;
    ModeReseau = 0; // A priori
    dhcpOn = 1;     // Au cas ou l'on change de mapping des adresses LAN
    if (ESP32_Type == CARTE_ETHERNET) {
      ESP32_Type = CARTE_INCONNU;
    }
    SauveConfig();
  }
  if (sw.indexOf("password:") >= 0) {
    password = valeur;
    SauveConfig();
  }
  if (sw.indexOf("ETH") >= 0) {
    ESP32_Type = CARTE_ETHERNET;
    SauveConfig();
  }
  if (sw.indexOf("dispPw") >= 0) {
    dispPw = !dispPw;
    if (dispPw)
      MyPrintf("Consommation - Injection en Watt\n");
  }
  if (sw.indexOf("dispAct") >= 0) {
    dispAct = !dispAct;
    if (dispAct)
      MyPrintf("Ouverture en %% des actionneurs\n");
  }
  if (sw.indexOf("configuration") >= 0) {
    File file = LittleFS.open("/Configuration.json", "r");
    String json = file.readString(); // lit tout le fichier
    file.close();
    JsonDocument conf;
    DeserializationError error = deserializeJson(conf, json);
    if (error) {
      MyPrintf("Erreur de parsing de la configuration: %s\n", error.c_str());
      return;
    }
    String sortie;
    serializeJsonPretty(conf, sortie);
    MyPrintf("%s\n", sortie.c_str());
  }
  if (sw.indexOf("dispGPIO:") >= 0) {
    SplitS(valeur, Before, "/", After);
    LookPin = Before.toInt();
    LookPeriode = After.toInt();
  }
  if (sw.indexOf("mem") >= 0) {
    BilanMemoire();
  }

  if ((sw.indexOf("H") >= 0 || sw.indexOf("?") >= 0) && p == -1) {
    MessageCommandes();
  }

  if (SerialIn.length() > 0)
    MyPrintf(">>%s\n", SerialIn.c_str());
  SerialIn = "";
}
void WebSocketSerial(String commande) {
  SerialIn = commande;
  DecodeSerial();
}
void InitMessages() {
  for (int i = 0; i < 2048; i++) {
    MessageBrute[i] = '\0';
  }
  idxMessageBrute = 0;
}

void StockMessagef(const char *format, ...) {
  va_list args, args2;
  va_start(args, format);
  va_copy(args2, args);                          // copie pour le 2ème appel
  int len = vsnprintf(nullptr, 0, format, args); // appel à vide -> retourne la taille nécessaire
  va_end(args);

  if (len <= 0) {
    va_end(args2);
    return;
  }

  char *buf = (char *)malloc(len + 1); // alloue exactement ce qu'il faut
  if (buf == nullptr) {
    va_end(args2);
    return;
  }

  vsnprintf(buf, len + 1, format, args2); // vrai formatage
  va_end(args2);
  char temp[300];
  int n;

  if (DATE_ == "") {
    MyPrintf("%s\n", buf);
    n = snprintf(temp, sizeof(temp), "%s\n", buf);
  } else {
    MyPrintf("%s %s\n", DATE_.c_str(), buf);
    n = snprintf(temp, sizeof(temp), "%s %s\n", DATE_.c_str(), buf);
  }

  if (n > 0) {
    for (int i = 0; i < n; i++) {
      MessageBrute[idxMessageBrute] = temp[i];
      idxMessageBrute = (idxMessageBrute + 1) & 0x7FF;
    }
  }
}
void StockMessagefdansIT(const char *format, ...) {
  va_list args, args2;
  va_start(args, format);
  va_copy(args2, args);                          // copie pour le 2ème appel
  int len = vsnprintf(nullptr, 0, format, args); // appel à vide -> retourne la taille nécessaire
  va_end(args);

  if (len <= 0) {
    va_end(args2);
    return;
  }

  char *buf = (char *)malloc(len + 1); // alloue exactement ce qu'il faut
  if (buf == nullptr) {
    va_end(args2);
    return;
  }

  vsnprintf(buf, len + 1, format, args2); // vrai formatage
  va_end(args2);
  char temp[300];
  int n;

  if (DATE_ == "") {
    SeriePrintln(String(buf));
    n = snprintf(temp, sizeof(temp), "%s\n", buf);
  } else {
    SeriePrintln(String(DATE_.c_str()) + " " + String(buf));
    n = snprintf(temp, sizeof(temp), "%s %s\n", DATE_.c_str(), buf);
  }

  if (n > 0) {
    for (int i = 0; i < n; i++) {
      MessageBrute[idxMessageBrute] = temp[i];
      idxMessageBrute = (idxMessageBrute + 1) & 0x7FF;
    }
  }
}

// Telnet et Serial
//****************
//  commandes disponibles par port serie ou Telnet
const char *helpSerial = R"====(
=======================================================================================================
Commandes pour configuration par le port série, Telnet ou la page Terminal.
Respectez les majuscules, la ponctuation et terminez par la touche 'Enter'

ssid:x        | Pour définir le nom x du Wi-Fi à utiliser
password:y    | Pour définir le mot de passe y du Wi-Fi
restart       | Pour redémarrer l'ESP32 sans appui sur le bouton EN
dispPw        | Pour afficher les mesures de puissance Pw (on/off)
dispAct       | Pour afficher les ouvertures des actionneurs (on/off)
dispGPIO:x/y  | Oscilloscope pour afficher l'état du GPIO x avec un échantillonnage de y microsecondes
ETH01         | Bascule sur la config Ethernet avec bus RMII et LAN8720
configuration | Pour afficher le fichier de configuration du routeur
mem           | Pour afficher l'utilisation de la mémoire disponible
M             | Pour répéter la dernière commande
              |      
H ou ?        | pour avoir cette aide
=======================================================================================================
)====";

void MessageCommandes() {
  String M = helpSerial;
  String Before;
  while (M.indexOf("\n") >= 0) { // Decoupe pour Telnet
    SplitS(M, Before, "\n", M);
    MyPrintf("%s\n", Before.c_str());
  }
}
void Init_TelnetServer() {
  telnetServer.begin();
  telnetServer.setNoDelay(true);
  MyPrintf("Serveur Telnet actif sur le port 23\n");
}
void GestionTelnet() {
  // Vérifie si un nouveau client Telnet
  if (telnetServer.hasClient()) {
    if (telnetClient && telnetClient.connected()) {
      telnetClient.stop(); // Déconnecter ancien client
    }
    telnetClient = telnetServer.accept();
    SeriePrintln("Nouveau client Telnet : " + nomRouteur + " connecté !");
    telnetClient.println("Bienvenue !");
    MessageCommandes();
  }
}
// --- Fonction de sortie partagée ---
void SeriePrint(const String &message) {
  Serial.print(message);  // Sortie sur port série USB/CDC
  Serial0.print(message); // Sortie sur port série classique
  if (telnetClient && telnetClient.connected()) {
    telnetClient.print(message); // Sortie sur Telnet
  }
  OledPrint(message);
}
void SeriePrintln(const String &message) {
  Serial.println(message);
  Serial0.println(message);
  if (telnetClient && telnetClient.connected()) {
    telnetClient.println(message);
  }
  OledPrintln(message);
}

// Telnet et Serial
// ****************

// Fonction de sortie partagée Serial & Telnet - A NE PAS FAIRE SOUS IT
void MyPrintf(const char *format, ...) {
  va_list args, args2;
  va_start(args, format);
  va_copy(args2, args);                          // copie pour le 2ème appel
  int len = vsnprintf(nullptr, 0, format, args); // appel à vide -> retourne la taille nécessaire
  va_end(args);

  if (len <= 0) {
    va_end(args2);
    return;
  }

  char *buf = (char *)malloc(len + 1); // alloue exactement ce qu'il faut
  if (buf == nullptr) {
    va_end(args2);
    return;
  }

  vsnprintf(buf, len + 1, format, args2); // vrai formatage
  va_end(args2);

  SeriePrint(buf);

  TerminalPrint(buf);
  Ec_Printf(buf);
  OledPrintf(buf);
  free(buf);
}

// SORTIE PUISSANCES

void SortiePuissance() {
  if (!dispPw)
    return;
  bool sortieTitre = false;
  if (idxLigne == 0) {
    sortieTitre = true;
  }
  idxLigne++;
  idxLigne %= 11; // Réinitialise l'index si nécessaire
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    for (int8_t canalNum = 0; canalNum < NB_CANAUX_PAR_SOURCE; canalNum++) {
      if (LaSource[source].CanalVoie[canalNum] >= 0) {
        if (sortieTitre) {
          String N = LaSource[source].CanalNom[canalNum].substring(0, 19);
          MyPrintf("|%20s", N.c_str()); // La mise en page n'aime pas les accents!!!! Pb UTF8
        } else {
          int8_t canal = source * 3 + canalNum;
          MyPrintf("|%20d", PuissanceS[canal] - PuissanceI[canal]);
        }
      }
    }
  }

  MyPrintf("|\n");
  sortieTitre = false;
}
void SortieOuverture() {
  if (!dispAct)
    return;
  bool sortieTitre = false;
  if (idxLigne == 0) {
    sortieTitre = true;
  }
  idxLigne++;
  idxLigne %= 11; // Réinitialise l'index si nécessaire
  for (int i = 0; i < NbActions; i++) {
    if (sortieTitre) {
      String N = BlocsActions[i].Nom.substring(0, 19);
      MyPrintf("|%20s", N.c_str());
    } else {
      MyPrintf("|%20d", 100 - Retard[i]);
    }
  }
  MyPrintf("|\n");
  sortieTitre = false;
}
