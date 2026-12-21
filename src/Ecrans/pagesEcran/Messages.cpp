#include "Ecrans/pagesEcran/Messages.h"
#include "Ecrans/pagesEcran/WiFiList.h"
#include "Ecrans/Ecran.h"
#include "commonFX.h"
#include "config.h"
#include "Cartes/carte.h"

static uint16_t compteurLoopMessage = 0, MesIdxDebut = 0, MesIdxFin = 0;
EXT_RAM_BSS_ATTR char MessageEcran[8192];

static Bouton BoutonWiFi =    {0, 0, 50, 20, "WiFi"};

void PageMessages();
void PageMessagesLive();
void PageMessagesLiveDY(int16_t DeltaTouchY, int16_t Tx, int16_t Ty);
void PageMessagesForce();

void PageMessages() {
  CanvaRef->fillScreen(CoulFond);
}
void PageMessagesLiveDY(int16_t DeltaTouchY, int16_t Tx, int16_t Ty) { // ON a un defile vertical du doigt
  if (abs(DeltaTouchY) > 30) {                 // Messages
    int16_t deltaLigne = abs(int(DeltaTouchY / 10));
    while (MesIdxDebut != MesIdxFin && deltaLigne != 0) {
      if (MessageEcran[MesIdxDebut] == '\n')
        deltaLigne--;
      if (DeltaTouchY < 0) {
        MesIdxDebut = (MesIdxDebut + 1) & 0x1FFF;
      } else {
        MesIdxDebut = (MesIdxDebut - 1) & 0x1FFF;
      }
    }
    compteurLoopMessage = 0;
    PageMessagesLive();      // On trace les messages à l'écran
    compteurLoopMessage = 2; // pour mettre en pause le défilement
  } else {
    if (Bouton_Appui(BoutonWiFi, Tx, Ty, CanvaBase)) {
      PageDelta = 0;
      PageDeltaY = 0;
      WifiListSetup();
    }
  }
}

// Tracé immédiat des messages (utilisé au changement de page)
void PageMessagesForce() {
  compteurLoopMessage = 0;
  PageMessagesLive();
}

void PageMessagesLive() {

  compteurLoopMessage = (compteurLoopMessage + 1) & 0x1F;
  if (compteurLoopMessage == 1) {
    int16_t EcranH20;
    EcranH20 = EcranH - 20;
    CanvaRef->setFont(u8g2_font_6x10_tf);
    CanvaRef->setTextSize(1);
    CanvaRef->setTextColor(CoulMesTexte);
    CanvaRef->setTextWrap(true);
    int16_t p = -1;
    CanvaRef->fillRect(0, 20, EcranW, EcranH20, CoulMesFond);
    CanvaRef->setCursor(0, 40);
    uint16_t idx = MesIdxDebut;
    while (idx != MesIdxFin && CanvaRef->getCursorY() < EcranH20) {
      CanvaRef->print(MessageEcran[idx]);
      if (p == -1 && MessageEcran[idx] == '\n')
        p = idx;
      idx++;
      idx = idx & 0x1FFF;
    }
    if (CanvaRef->getCursorY() >= EcranH20) {
      p++;
      p = p & 0x1FFF;
      MesIdxDebut = p; // Ligne d'après
      CanvaRef->fillRect(0, 0, EcranW, 20, CoulFond);
      CanvaRef->setFont(u8g2_font_10x20_tf);
      PrintCentre(CanvaRef, "MESSAGES", CanvaRef->width() / 2, 17, 1);
      BoutonWiFi.X0 = CanvaRef->width() - BoutonWiFi.W- 10;
     Bouton_Trace(BoutonWiFi, RGB565_WHITE, CanvaRef);   
      compteurLoopMessage = 0;
    }
  }
}



void Ec_Printf(const char *buf) {
  if (ESP32_Type != CARTE_ECRAN)
    return;
char latin[512];
 int k = 0;
 for (int i = 0; buf[i] != '\0' && k < sizeof(latin) - 1;) {

    uint8_t c = (uint8_t)buf[i];
    uint16_t cp = c;
    int n = 1;

    if ((c & 0xE0) == 0xC0 && buf[i + 1]) {
      cp = ((c & 0x1F) << 6) |
           ((uint8_t)buf[i + 1] & 0x3F);
      n = 2;
    }
    else if ((c & 0xF0) == 0xE0 &&
             buf[i + 1] && buf[i + 2]) {
      cp = ((c & 0x0F) << 12) |
           (((uint8_t)buf[i + 1] & 0x3F) << 6) |
           ((uint8_t)buf[i + 2] & 0x3F);
      n = 3;
    }

    switch (cp) {
      case 0x20AC: latin[k++] = (char)0xA4; break;
      case 0x0160: latin[k++] = (char)0xA6; break;
      case 0x0161: latin[k++] = (char)0xA8; break;
      case 0x017D: latin[k++] = (char)0xB4; break;
      case 0x017E: latin[k++] = (char)0xB8; break;
      case 0x0152: latin[k++] = (char)0xBC; break;
      case 0x0153: latin[k++] = (char)0xBD; break;
      case 0x0178: latin[k++] = (char)0xBE; break;
      case 0x2705: latin[k++] = (char)0xBB; break;
      case 0x26A0: latin[k++] = (char)0xA4; break;
      case 0xFE0F: latin[k++] = ' '; break;
      default:
        latin[k++] = (cp <= 0xFF) ? (char)cp : '?';
    }

    i += n;
  }
  latin[k] = '\0';


  for (int i = 0; latin[i] != '\0'; i++) {
    MessageEcran[MesIdxFin] = latin[i];
    MesIdxFin++;
    MesIdxFin = MesIdxFin & 0x1FFF;
  }
  compteurLoopMessage = 0;
}

