#include "Ecrans/pagesEcran/Gauges.h"
#include "BlocActions.h"
#include "Ecrans/Ecran.h"
#include "Puissance.h"
#include "commonFX.h"
#include "config.h"
#include "Communications/comSortie.h"

void PageGauges();
void PageGaugesLive();
void Trace_Gauge(int16_t Cx, int16_t Cy, int R, bool Puissance, String Nom, int Valeur);
String NomsS[12];
int16_t CxS[12], CyS;
int Canal_Source[12];
int nb_Source = 0;
int R_S;
String NomsA[12];
int16_t CxA[12], CyA, Wx;
int nb_Action = 0;
int R_A, R;
int8_t compteur_boucle = 0;
void PageGauges() {
  CanvaRef->setTextColor(CoulTexte);
  CanvaRef->fillScreen(CoulFond);
  CanvaRef->fillRect(0, 0, EcranW, 20, CoulFond);
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, nomRouteur, EcranW / 2, 17, 1);
  // Recherche des  Canaux Puissance à afficher
  nb_Source = 0;
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    for (int8_t canalV = 0; canalV < NB_CANAUX_PAR_SOURCE; canalV++) {
      if (LaSource[source].CanalVoie[canalV] >= 0) {
        NomsS[nb_Source] = LaSource[source].CanalNom[canalV];
        Canal_Source[nb_Source] = source * 3 + canalV;
        nb_Source++;
      }
    }
  }
  if (nb_Source > 0) {
    Wx = EcranW / (2 * nb_Source);
    R = 0.8 * Wx;
    R_S = min(R, 90);
    CyS = 140;
    for (int i = 0; i < nb_Source; i++) {
      CxS[i] = Wx * (2 * i + 1);
    }
  }

  // Les actionneurs
  nb_Action = 0;
  int nb_action_visible = 0;
  for (int iAct = 0; iAct < NbActions; iAct++) {
    NomsA[nb_Action] = BlocsActions[iAct].Nom;
    nb_Action++;
    if (BlocsActions[iAct].Gpio>1) {  //On retire GPIO1 pour l'allumage ecran
      nb_action_visible++;
    }
  }
  if (nb_action_visible> 0) {
    Wx = EcranW / (2 * nb_action_visible);
    R = 0.8 * Wx;
    R_A = min(R, 90);
    CyA = 280;
    nb_action_visible = 0;
    for (int i = 0; i < nb_Action; i++) {
      if (BlocsActions[i].Gpio>1){
        CxA[i] = Wx * (2 * nb_action_visible + 1);
        nb_action_visible++;
      } else{
        CxA[i] = -1; // Marque comme non visible
      }
    }
  }
}
void PageGaugesLive() {
  compteur_boucle++;
  compteur_boucle = compteur_boucle % 4;
  if (compteur_boucle == 1) {
    CanvaRef->fillRect(0, 20, EcranW, EcranH - 20, CoulFond); // Retire sous le nom

    for (int i = 0; i < nb_Source; i++) {
      int Pw = PuissanceS[Canal_Source[i]] - PuissanceI[Canal_Source[i]];
      Trace_Gauge(CxS[i], CyS, R_S, true, NomsS[i], Pw);
    }
    for (int i = 0; i < nb_Action; i++) {
      if (CxA[i] >= 0)
        Trace_Gauge(CxA[i], CyA, R_A, false, NomsA[i], 100 - Retard[i]);
    }

    CanvaRef->setFont(u8g2_font_10x20_tf);
    CanvaRef->setTextColor(CoulTexte, CoulFond);
    PrintGauche(CanvaRef, DATE_, 0, EcranH - 4, 1);
  }
}

void Trace_Gauge(int16_t Cx, int16_t Cy, int R, bool Puissance, String Nom, int Valeur) {
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, Nom, Cx, Cy - R - 10, 1); 
  int R0 = 0.8 * R;
  int Teta0 = -180;
  int Teta1;
  String Sval;
  if (Puissance) {
    Teta1 = Teta0 + 180 * 100 / 400;
    CanvaRef->fillArc(Cx, Cy, R0, R, Teta0, Teta1, RGB565_BLUE);
    Teta0 = Teta1;
    Teta1 = -180 + 180 * 200 / 400;
    CanvaRef->fillArc(Cx, Cy, R0, R, Teta0, Teta1, RGB565_GREEN);
    Teta0 = Teta1;
    Teta1 = -180 + 180 * 300 / 400;
    CanvaRef->fillArc(Cx, Cy, R0, R, Teta0, Teta1, RGB565_ORANGE);
    Teta0 = Teta1;
    Teta1 = 0;
    CanvaRef->fillArc(Cx, Cy, R0, R, Teta0, Teta1, RGB565_RED);
    Sval = String(Valeur) + "W";
    Valeur = min(Valeur, 4000);
    Valeur = max(Valeur, -4000);
    Teta0 = -180 + 180 * (Valeur + 4000) / 8000;
  } else {
    for (int Tc = 0; Tc < 180; Tc = Tc + 10) {
      Teta1 = Teta0 + 10;
      CanvaRef->fillArc(Cx, Cy, R0, R, Teta0, Teta1, HSLtoRGB565(Tc, 100, 50));
      Teta0 = Teta1;
    }
    Sval = String(Valeur) + "%";
    Teta0 = -180 + 180 * Valeur / 100;
  }
  float T = float(Teta0) * 3.14 / 180.0; // Conversion en radians
  R0 = 0.9 * R0;
  CanvaRef->fillTriangle(Cx + R * cos(T), Cy + R * sin(T), Cx + R0 * cos(T - 0.2), Cy + R0 * sin(T - 0.2), Cx + R0 * cos(T + 0.2),
                         Cy + R0 * sin(T + 0.2), RGB565_WHITE); // Aiguille
  PrintCentre(CanvaRef, Sval, Cx, Cy + 10, 2);                  // Affiche la valeur
}