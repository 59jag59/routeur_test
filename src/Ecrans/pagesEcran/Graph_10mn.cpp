#include "Ecrans/pagesEcran/Graph_10mn.h"
#include "Ecrans/Ecran.h"
#include "config.h"
#include "Historique.h"

static int8_t compteur_boucle = 0;
void PageGraph_10mn() {

  CanvaRef->fillScreen(CoulGrFond);
  CanvaRef->setTextColor(CoulTexte);
  CanvaRef->fillRect(EcranW / 4, 0, EcranW / 2, 20, CoulFond);
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, "PUISSANCES 10 mn", EcranW / 2, 17, 1);
  CanvaRef->setTextWrap(false);
}

void PageGraph_10mnLive() {
  compteur_boucle++;
  compteur_boucle = compteur_boucle % 4;
  if (compteur_boucle == 1) {

    int nb_canaux = 0;
    int16_t EcranH20 = EcranH - 20;
    int16_t EcranH40 = EcranH - 40;
    int16_t EcranH42 = EcranH40 / 2;
    int16_t EcranH2 = EcranH / 2;
    int16_t X0 = 30;
    int16_t GrW = EcranW - X0;
    PageGraph_10mn();
    int max = 1300;
    int min = -1300;
    for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
      for (int8_t canalV = 0; canalV < NB_CANAUX_PAR_SOURCE; canalV++) {
        if (LaSource[source].CanalVoie[canalV] >= 0) {
          nb_canaux++;
          int8_t canal = source * 3 + canalV;
          auto it = std::max_element(std::begin(tabPw_2s[canal]), std::end(tabPw_2s[canal]));
          if (*it > max)
            max = *it;
          auto it_min = std::min_element(std::begin(tabPw_2s[canal]), std::end(tabPw_2s[canal]));
          if (*it_min < min)
            min = *it_min;
          if (-min > max)
            max = -min;
        }
      }
    }
    CanvaRef->setTextColor(CoulTexte);
    uint16_t gris_fonce = HSLtoRGB565(0, 0, 20);
    for (int P = 0; P < max; P = P + 1000) {
      int y = EcranH2 - EcranH42 * P / max;
      CanvaRef->writeFastHLine(X0, y, GrW, gris_fonce);
      PrintDroite(CanvaRef, String(P / 1000), X0, y, 1);
      y = EcranH2 + EcranH42 * P / max;
      CanvaRef->writeFastHLine(X0, y, GrW, gris_fonce);
      PrintDroite(CanvaRef, String(-P / 1000), X0, y, 1);
    }
    PrintGauche(CanvaRef, "kW", X0, 32, 1);
    int numCanal = 0;
    int16_t x = 0, y = 0;
    int16_t prevX = 0, prevY = 0;
    if (nb_canaux > 0) {
      for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
        for (int8_t canalV = 0; canalV < NB_CANAUX_PAR_SOURCE; canalV++) {
          if (LaSource[source].CanalVoie[canalV] >= 0) {
            int8_t canal = source * 3 + canalV;
            int16_t idx = IdxStock2s;
            uint16_t couleur = HSLtoRGB565(numCanal * 360.0f / nb_canaux, 100.0f, 50.0f);

            for (int16_t i = 0; i < HIST_2S_10MN; i++) {
              x = X0 + i * GrW / HIST_2S_10MN;
              y = EcranH2 - EcranH42 * tabPw_2s[canal][idx] / max;
              idx = (idx + 1) % HIST_2S_10MN;
              if (i == 0) {
                CanvaRef->drawPixel(x, y, couleur);
              } else {
                // Relier le point précédent au point actuel pour lisser la courbe
                CanvaRef->drawLine(prevX, prevY, x, y, couleur);
                int16_t y2 = y + 1;
                if (y2 != EcranH2)
                  CanvaRef->drawLine(prevX, prevY + 1, x, y2, couleur); // Epaisseur
              }
              prevX = x;
              prevY = y;
            }
            CanvaRef->setTextColor(couleur);
            PrintCentre(CanvaRef, LaSource[source].CanalNom[canalV], (float(numCanal) + 0.5) * EcranW / nb_canaux, EcranH - 12, 1);
            numCanal++;
          }
        }
      }
    }
    CanvaRef->writeFastHLine(X0, EcranH2, GrW, CoulTexte);
    CanvaRef->setTextColor(CoulTexte);
    for (int mn = 1; mn <= 9; mn++) {
      x = EcranW - mn * GrW / 10;
      CanvaRef->writeFastVLine(x, EcranH2, 5, CoulTexte);
      PrintGauche(CanvaRef, String(mn), x - 2, EcranH2 + 12, 1);
    }
    PrintDroite(CanvaRef, "mn", EcranW, EcranH2 - 10, 1);
    CanvaRef->writeFastVLine(X0, 20, EcranH40, CoulTexte);
  }
}
