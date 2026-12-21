#include "Ecrans/pagesEcran/Temperatures_48h.h"
#include "Ecrans/Ecran.h"
#include "config.h"
#include "Heure.h"
#include "Historique.h"

static int8_t compteur_boucle = 0;
void PageTemperatures_48h();
void PageTemperatures_48hLive();

void PageTemperatures_48h() {
  CanvaRef->fillScreen(CoulGrFond);
  CanvaRef->setTextColor(CoulTexte);
  CanvaRef->fillRect(EcranW / 4, 0, EcranW / 2, 20, CoulFond);
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, "TEMPERATURES 48 h", EcranW / 2, 17, 1);
  CanvaRef->setTextWrap(false);
}
void PageTemperatures_48hLive() {
  compteur_boucle++;
  compteur_boucle = compteur_boucle % 10;
  if (compteur_boucle == 1) {

    int16_t EcranH20 = EcranH - 20;
    int16_t EcranH45 = EcranH - 45;
    int16_t EcranH65 = EcranH - 65;
    int16_t EcranH2 = EcranH / 2;
    int16_t X0 = 30;
    int16_t GrW = EcranW - X0;
    PageTemperatures_48h();
    int max = 250; // en dixième de degrés
    int min = 0;
    int16_t nb_canaux = 0;
    for (int8_t canal = 0; canal < CANAUX_TEMPERATURE; canal++) {
      if (Source_Temp[canal] != "tempNo") {
        nb_canaux++;

        auto it = std::max_element(std::begin(tabTemp_5mn[canal]), std::end(tabTemp_5mn[canal]));
        if (*it > max)
          max = *it;
        for (int16_t i = 0; i < HIST_5MN_48H; i++) {
          if (tabTemp_5mn[canal][i] < min && tabTemp_5mn[canal][i] > -1000) { // Pour retirer valeur tableau non encore remplie
            min = tabTemp_5mn[canal][i];
          }
        }
      }
    }
    max = max / 10; // degrés
    min = min / 10; // degrés
    max = (int(max / 10 + 1) * 10);
    min = (int(min / 10) * 10);

    CanvaRef->setTextColor(CoulTexte);
    uint16_t gris_fonce = HSLtoRGB565(0, 0, 20);
    for (int P = min; P <= max; P = P + 10) {
      int y = EcranH45 - EcranH65 * (P - min) / (max - min);
      CanvaRef->writeFastHLine(X0, y, GrW, gris_fonce);
      PrintDroite(CanvaRef, String(P), X0, y, 1);
    }
    PrintGauche(CanvaRef, "°C", X0, 32, 1);

    int16_t x = 0, y = 0;
    int16_t prevX = 0, prevY = 0;

    for (int8_t canal = 0; canal < CANAUX_TEMPERATURE; canal++) {
      if (Source_Temp[canal] != "tempNo") {

        int16_t idx = IdxStock5mn;
        uint16_t couleur = HSLtoRGB565(canal * 360.0f / CANAUX_TEMPERATURE, 100.0f, 50.0f);
        bool plotStarted = false;
        for (int16_t i = 0; i < HIST_5MN_48H; i++) {
          if (tabTemp_5mn[canal][idx] > -1000) {
            // Pour retirer valeur tableau non encore remplie
            x = X0 + i * GrW / HIST_5MN_48H;
            y = EcranH45 - EcranH65 * (tabTemp_5mn[canal][idx] / 10 - min) / (max - min);
            if (!plotStarted) {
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
            plotStarted = true;
          }
        }
        idx = (idx + 1) % HIST_5MN_48H;
        CanvaRef->setTextColor(couleur);
        PrintCentre(CanvaRef, nomTemperature[canal], (float(canal) + 0.5) * EcranW / nb_canaux, EcranH - 12, 1);
      }
    }

    CanvaRef->writeFastHLine(X0, EcranH45, GrW, CoulTexte);
    CanvaRef->setTextColor(CoulTexte);
    int16_t x0 = GrW * Int_Minute / (60 * 48);
    for (int h = 0; h <= 46; h = h + 4) {
      x = EcranW - x0 - h * GrW / 48;
      CanvaRef->writeFastVLine(x, EcranH45, 5, CoulTexte);
      PrintGauche(CanvaRef, String((48 + Int_Heure - h) % 24), x - 2, EcranH45 + 12, 1);
    }
    PrintDroite(CanvaRef, "h", EcranW, EcranH45 - 10, 1);
    CanvaRef->writeFastVLine(X0, 20, EcranH65, CoulTexte);
  }
}
