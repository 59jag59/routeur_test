#include "Ecrans/pagesEcran/WiFiList.h"
#include "Cartes/carte.h"
#include "Communications/Internet.h"
#include "Communications/comSortie.h"
#include "config.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/pagesEcran/Clavier.h"
#include "Ecrans/pagesEcran/Messages.h"
#include "commonFX.h"
#include <Arduino.h>
#include <Stockage.h>
#include <WiFi.h>

String Format2_WiFi(int num, const String &nom, int niveau); //
static int nbWifi = 0, iSelected = -1;                       // Nombre de réseaux trouvés et index du réseau sélectionné
static String ssidList[6];                                   // SSID du réseau sélectionné

static Bouton Boutons[6] = {};

void WifiListSetup() {
  if (ESP32_Type != CARTE_ECRAN)
    return;
  PageActu = PAGE_WIFI_LIST;
  CanvaBase->setFont(u8g2_font_helvB18_tf);
  CanvaBase->setTextColor(RGB565_WHITE);
  CanvaBase->fillScreen(HSLtoRGB565(0, 0, 25));
  PrintCentre(CanvaBase, "Liste WiFi", EcranW / 2, 30, 1);
  PrintCentre(CanvaBase, "Scan Start", EcranW / 2, 100, 1);
  CanvaBase->flush();

  WIFIbug = 0;

  int etat = WiFi.scanComplete();

  if (etat == WIFI_SCAN_RUNNING) {
    MyPrintf("Scan déjà en cours\n");
    return;
  }

  WiFi.setAutoReconnect(false); // évite que la pile relance une connexion en arrière-plan
  WiFi.disconnect(true, true);
  delay(200);

  // Forcer le mode client WiFi
  WiFi.mode(WIFI_STA);
  delay(200);
  // WiFi.disconnect();

  WiFi.scanDelete();
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);

  nbWifi = WiFi.scanNetworks();
  delay(500);
  PrintCentre(CanvaBase, "Scan Terminé", EcranW / 2, 150, 1);
  CanvaBase->flush();
  delay(100);
  CanvaBase->fillRect(0, 40, EcranW, EcranH - 48, RGB565_GREY);
  if (nbWifi >= 6)
    nbWifi = 6; // Limite à 6 réseaux pour éviter les débordements
  if (nbWifi <= 0) {
    PrintCentre(CanvaBase, "Pas de réseau", EcranW / 2, 80, 1);
    CanvaBase->flush();
    delay(1000);

    PageMessages();

    PageMessagesForce();
    AfficherRef(); // memcpy + flush (CanvaRef a la même organisation que CanvaBase)
    PageActu = PAGE_MESSAGES;
  } else {
    CanvaBase->fillRoundRect(7, 54, EcranW - 14, nbWifi * 30 + 40, 8, RGB565_NAVY);
    CanvaBase->drawRoundRect(7, 54, EcranW - 14, nbWifi * 30 + 40, 8, RGB565_WHITE);
    CanvaBase->setFont(u8g2_font_10x20_mf);
    PrintCentre(CanvaBase, "|Nr|            SSID             |  RSSI |", EcranW / 2, 74, 1);
    for (int i = 0; i < nbWifi; i++) {
      ssidList[i] = WiFi.SSID(i);
      int rssi = WiFi.RSSI(i);

      Boutons[i].X0 = 15;
      Boutons[i].Y0 = 90 + i * 30; // Position Y pour chaque réseau
      Boutons[i].W = EcranW - 30;
      Boutons[i].H = 26;
      Boutons[i].Texte = Format2_WiFi(i + 1, ssidList[i], rssi);
      Bouton_Trace(Boutons[i], RGB565_WHITE, CanvaBase);
    }
  }
  CanvaBase->flush();
  WiFi.scanDelete();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  
  if (ModeReseau < 2) {     
          WiFi.begin(ssid.c_str(), password.c_str());           
    }
  
}

String Format2_WiFi(int num, const String &nom, int niveau) {
  char value[100];
  sprintf(value, "|%2d|%-28s|%3d dBm|", num, nom.c_str(), niveau);
  return String(value);
}

void handleTouch_WifiList(uint16_t touchX, uint16_t touchY, int16_t DeltaTouchY) {
  if (abs(DeltaTouchY) > 30) {
    PageMessages();
    PageMessagesForce();
    AfficherRef(); // memcpy + flush (CanvaRef a la même organisation que CanvaBase)
    CanvaBase->flush();
    PageActu = PAGE_MESSAGES;

  } else {
    for (int i = 0; i < nbWifi; ++i) {
      if (Bouton_Appui(Boutons[i], touchX, touchY, CanvaBase)) {

        Bouton_Trace(Boutons[i], RGB565_RED, CanvaBase);
        delay(300);
        ssid = String(ssidList[i]);
        PageActu = PAGE_CLAVIER;
        delay(300);
        setup_clavier();
        return;
      } else {
        Bouton_Trace(Boutons[i], RGB565_WHITE, CanvaBase);
      }
    }
  }
}
