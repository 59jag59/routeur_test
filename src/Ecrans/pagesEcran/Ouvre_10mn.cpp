#include "Ecrans/pagesEcran/Ouvre_10mn.h"
#include "Ecrans/Ecran.h"
#include "Historique.h"
#include "config.h"

static int8_t compteur_boucle = 0;
void PageOuvre_10mn();
void PageOuvre_10mnLive();

void PageOuvre_10mn() {
  CanvaRef->fillScreen(CoulGrFond);
  CanvaRef->setTextColor(CoulTexte);
  CanvaRef->fillRect(EcranW / 4, 0, EcranW / 2, 20, CoulFond);
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, "OUVERTURES 10 mn", EcranW / 2, 17, 1);
  CanvaRef->setTextWrap(false);
}
void PageOuvre_10mnLive() {
  compteur_boucle++;
  compteur_boucle = compteur_boucle % 4;
  if (compteur_boucle == 1) {

    int16_t EcranH20 = EcranH - 20;
    int16_t EcranH45 = EcranH - 45;
    int16_t EcranH65 = EcranH - 65;
    int16_t EcranH2 = EcranH / 2;
    int16_t X0 = 30;
    int16_t GrW = EcranW - X0;
    PageOuvre_10mn();
    int max = 105;

    CanvaRef->setTextColor(CoulTexte);
    uint16_t gris_fonce = HSLtoRGB565(0, 0, 20);
    for (int P = 0; P <= 100; P = P + 25) {
      int y = EcranH45 - EcranH65 * P / max;
      CanvaRef->writeFastHLine(X0, y, GrW, gris_fonce);
      PrintDroite(CanvaRef, String(P), X0, y, 1);
    }
    PrintGauche(CanvaRef, "%", X0, 32, 1);

    int16_t x = 0, y = 0;
    int16_t prevX = 0, prevY = 0;
    if (NbActions > 0) {
      for (int8_t bloc = 0; bloc < NbActions; bloc++) {
        if (BlocsActions[bloc].Gpio > 1) { // On retire l'allumage écran GPIO1
          int16_t idx = IdxStock2s;
          uint16_t couleur = HSLtoRGB565(bloc * 360.0f / NbActions, 100.0f, 50.0f);

          for (int16_t i = 0; i < HIST_2S_10MN; i++) {
            x = X0 + i * GrW / HIST_2S_10MN;
            y = EcranH45 - EcranH65 * tabOuvre_2s[bloc][idx] / max;
            idx = (idx + 1) % HIST_2S_10MN;
            if (i == 0) {
              CanvaRef->drawPixel(x, y, couleur);
            } else {
              // Relier le point précédent au point actuel pour lisser la courbe
              CanvaRef->drawLine(prevX, prevY, x, y, couleur);
              int16_t y2 = y + 1;
              if (y2 != EcranH45)
                CanvaRef->drawLine(prevX, prevY + 1, x, y2, couleur); // Epaisseur
            }
            prevX = x;
            prevY = y;
          }
          CanvaRef->setTextColor(couleur);
          PrintCentre(CanvaRef, BlocsActions[bloc].Nom, (float(bloc) + 0.5) * EcranW / NbActions, EcranH - 12, 1);
        }
      }
    }
    CanvaRef->writeFastHLine(X0, EcranH45, GrW, CoulTexte);
    CanvaRef->setTextColor(CoulTexte);
    for (int mn = 1; mn <= 9; mn++) {
      x = EcranW - mn * GrW / 10;
      CanvaRef->writeFastVLine(x, EcranH45, 5, CoulTexte);
      PrintGauche(CanvaRef, String(mn), x - 2, EcranH45 + 12, 1);
    }
    PrintDroite(CanvaRef, "mn", EcranW, EcranH45 - 10, 1);
    CanvaRef->writeFastVLine(X0, 20, EcranH65, CoulTexte);
  }
}