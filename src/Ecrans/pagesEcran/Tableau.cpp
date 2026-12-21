#include "Ecrans/pagesEcran/Tableau.h"
#include "BlocActions.h"
#include "Ecrans/Ecran.h"
#include "Puissance.h"
#include "Sources/Source_Linky.h"
#include "commonFX.h"
#include "config.h"
static int8_t compteur_boucle = 0;
static Valeur ValeursP[9] = {{0, 0, 0, 0, "Titre", RGB565_BLACK, RGB565_LIGHTGREY, 0, 1},
                             {0, 0, 0, 0, "Soutirée", RGB565_BLACK, RGB565_LIGHTGREY, 0, 1},
                             {0, 0, 0, 0, "Injectée", RGB565_BLACK, RGB565_LIGHTGREY, 0, 1},
                             {0, 0, 0, 0, "P(W)", RGB565_BLACK, RGB565_RED, -1, 2},
                             {0, 0, 0, 0, "001", RGB565_BLACK, RGB565_RED, 1, 2},
                             {0, 0, 0, 0, "002", RGB565_BLACK, RGB565_RED, 1, 2},
                             {0, 0, 0, 0, "E(Wh)", RGB565_BLACK, RGB565_YELLOW, -1, 2},
                             {0, 0, 0, 0, "003", RGB565_BLACK, RGB565_YELLOW, 1, 2},
                             {0, 0, 0, 0, "004", RGB565_BLACK, RGB565_YELLOW, 1, 2}};

static EtatAct EtatActs[6] = {{0, 0, 0, 0, "Nom", RGB565_WHITE, RGB565_DARKGREY, 1},     {0, 0, 0, 0, "Hequiv.", RGB565_WHITE, RGB565_DARKGREY, 1},
                              {0, 0, 0, 0, "Forçage", RGB565_WHITE, RGB565_DARKGREY, 1}, {0, 0, 0, 0, "0%", RGB565_WHITE, RGB565_DARKGREY, 2},
                              {0, 0, 0, 0, "0:10", RGB565_WHITE, RGB565_DARKGREY, 2},    {0, 0, 0, 0, "0mn", RGB565_WHITE, RGB565_DARKGREY, 2}};
static Bouton BoutonF[4] = {
    {0, 0, 40, 25, "ON"}, {0, 0, 40, 25, "OFF"}, {0, 0, 40, 25, "ON"}, {0, 0, 40, 25, "OFF"}}; // 2 groupes de 2 boutons pour 2 actionneurs
// Tableau consommations
int16_t W, Hconso, H, H0 = 150, H1, H2;
int16_t xV0 = 5;
int16_t yV0 = 150;

void TraceTarif();
void PageTableauLive();
void Valeur_Trace(int xV0, int yV0, Valeur &B);
void PageTableauLiveDY(int16_t DeltaTouchY, int16_t Tx, int16_t Ty);
void AffectationValeurs(int source, int canal);
void Trace_Angle(int Y, int source, int canal);
void EtatActs_Trace(int xV0, int yV0, EtatAct &B);
void AffectationActions(int iAct);

int champAffiche = 0, nb_Source_Action = 0;
int8_t SourceAction[NB_CANAUX_MAX + BLOCS_ACTION_MAX];
int8_t CanalSource[NB_CANAUX_MAX + BLOCS_ACTION_MAX];

uint16_t GrisFonce = RGB565_DARKGREY;
uint16_t GrisBleu = RGB565_LIGHTGREY;

void PageTableau() {
  // Tableau consommations
  W = EcranW / 4;
  H = EcranH / 8;
  GrisFonce = HSLtoRGB565(0, 0, 25);
  GrisBleu = HSLtoRGB565(240, 50, 25);
  CanvaRef->setTextColor(CoulTexte);
  CanvaRef->fillScreen(CoulFond);
  CanvaRef->fillRect(0, 0, EcranW, 20, CoulFond);
  CanvaRef->setFont(u8g2_font_10x20_tf);
  PrintCentre(CanvaRef, nomRouteur, EcranW / 2, 17, 1);

  // Recherche des  Canaux Puissance à afficher
  nb_Source_Action = 0;
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    for (int8_t canalV = 0; canalV < NB_CANAUX_PAR_SOURCE; canalV++) {
      if (LaSource[source].CanalVoie[canalV] >= 0) {
        SourceAction[nb_Source_Action] = source;
        CanalSource[nb_Source_Action] = canalV;
        nb_Source_Action++;
      }
    }
  }
  for (int i = 0; i < NbActions; i++) {
    if (BlocsActions[i].Gpio>1) {  //On retire GPIO1 pour l'allumage ecran
      SourceAction[nb_Source_Action] = i;
      CanalSource[nb_Source_Action] = -1;
      nb_Source_Action++;
    }
  }

  // Mise en page des tableaux de valeurs de puissance

  ValeursP[0].X0 = ValeursP[3].X0 = ValeursP[6].X0 = 0;
  ValeursP[1].X0 = ValeursP[4].X0 = ValeursP[7].X0 = W;
  ValeursP[2].X0 = ValeursP[5].X0 = ValeursP[8].X0 = 2 * W;
  ValeursP[0].Y0 = ValeursP[1].Y0 = ValeursP[2].Y0 = 0;
  ValeursP[3].Y0 = ValeursP[4].Y0 = ValeursP[5].Y0 = 3 + H / 2;
  ValeursP[6].Y0 = ValeursP[7].Y0 = ValeursP[8].Y0 = 3 + 3 * H / 2;

  for (int i = 0; i < 9; i++) {
    ValeursP[i].W = W - 5;
    if (i < 3) {
      ValeursP[i].H = ValeursP[i].H = H / 2;
    } else {
      ValeursP[i].H = H - 5;
    }
  }
  // Mise en page des tableaux de valeurs des actionneurs
  for (int i = 0; i < 6; i++) {
    EtatActs[i].W = W - 5;
    EtatActs[i].H = H - 5;
  }
  EtatActs[2].W = EtatActs[5].W = 2 * W - 3;
  EtatActs[0].X0 = EtatActs[3].X0 = 0;
  EtatActs[1].X0 = EtatActs[4].X0 = W;
  EtatActs[2].X0 = EtatActs[5].X0 = 2 * W;
  EtatActs[0].Y0 = EtatActs[1].Y0 = EtatActs[2].Y0 = 0;
  EtatActs[3].Y0 = EtatActs[4].Y0 = EtatActs[5].Y0 = H;
  EtatActs[3].Y0 = EtatActs[4].Y0 = EtatActs[5].Y0 = H;
  EtatActs[0].CouleurFond = EtatActs[1].CouleurFond = EtatActs[2].CouleurFond = GrisBleu;
  EtatActs[3].CouleurFond = EtatActs[4].CouleurFond = EtatActs[5].CouleurFond = GrisFonce;

  compteur_boucle = 0;
  PageTableauLive();
}

void PageTableauLiveDY(int16_t DeltaTouchY, int16_t Tx, int16_t Ty) { // Déplacement vertical page
  if (PageDeltaY == 0) {                                              // Un seul saut de page à la fois de source
    if (abs(DeltaTouchY) > 30) {                                      // Glissement vertical doigt
      if (DeltaTouchY > 0) {
        champAffiche = (champAffiche - 1 + nb_Source_Action) % nb_Source_Action;
        PageDeltaY = -140; // Marque le début d'un mouvement vertical
      } else {
        champAffiche = (champAffiche + 1) % nb_Source_Action;
        PageDeltaY = 140; // Marque le début d'un mouvement vertical
      }
      PageTableau(); // Mise en page du tableau avec le nouveau canal de puissance
    }
    if (abs(DeltaTouchY) < 20) {             // Tapotement doigt
      if (CanalSource[champAffiche] == -1) { // Actionneur d'affiché
        if (Bouton_Appui(BoutonF[0], Tx, Ty, CanvaBase)) {
          forceAction(SourceAction[champAffiche], 1); // Exemple : force ON
        }

        if (Bouton_Appui(BoutonF[1], Tx, Ty, CanvaBase)) {
          forceAction(SourceAction[champAffiche], -1); // Exemple : force OFF
        }
      }
      int idx = (1 + champAffiche) % nb_Source_Action;
      if (CanalSource[idx] == -1 && nb_Source_Action > 1) { // 2eme Actionneur d'affiché
        if (Bouton_Appui(BoutonF[2], Tx, Ty, CanvaBase)) {
          forceAction(SourceAction[idx], 1); // Exemple : force ON
        }
        if (Bouton_Appui(BoutonF[3], Tx, Ty, CanvaBase)) {
          forceAction(SourceAction[idx], -1); // Exemple : force OFF
        }
      }
    }
  }
}
void PageTableauLive() {
  compteur_boucle++;
  compteur_boucle = compteur_boucle % 4;
  if (compteur_boucle == 1) {
    int Yaffiche[2];
    Yaffiche[0] = 40;
    Yaffiche[1] = 180;
    int aMax = 2;
    if (nb_Source_Action == 1) {
      Yaffiche[0] = 100; // Que 1 seul tableau à afficher
      aMax = 1;
    }
    for (int a = 0; a < aMax; a++) {
      int idx = (a + champAffiche) % nb_Source_Action;
      if (CanalSource[idx] != -1) { // C'est une source de puissance

        AffectationValeurs(SourceAction[idx], CanalSource[idx]);
        for (int i = 0; i < 9; i++) {
          Valeur_Trace(xV0, Yaffiche[a], ValeursP[i]);
        }
        Trace_Angle(Yaffiche[a], SourceAction[idx], CanalSource[idx]);
      } else { // C'est un actionneur
        int a2 = a * 2;
        AffectationActions(SourceAction[idx]);
        for (int i = 0; i < 6; i++) {
          EtatActs_Trace(xV0, Yaffiche[a], EtatActs[i]);
          if (i == 5) {
            BoutonF[0 + a2].X0 = EtatActs[i].X0 + 5 + xV0;
            BoutonF[0 + a2].Y0 = EtatActs[i].Y0 + 5 + Yaffiche[a];
            BoutonF[1 + a2].X0 = EtatActs[i].X0 + EtatActs[i].W - 45 + xV0;
            BoutonF[1 + a2].Y0 = EtatActs[i].Y0 + 5 + Yaffiche[a];
            Bouton_Trace(BoutonF[0 + a2], RGB565_WHITE, CanvaRef);
            Bouton_Trace(BoutonF[1 + a2], RGB565_WHITE, CanvaRef);
          }
        }
      }
    }

    CanvaRef->setFont(u8g2_font_10x20_tf);
    CanvaRef->setTextColor(CoulTexte, CoulFond);
    String Date_ = DATE;
    Date_.replace('T', ' ');
    PrintGauche(CanvaRef, Date_, 0, EcranH - 4, 1);
    TraceTarif();
  }
}
void AffectationValeurs(int source, int canal) { // Valeurs du tableau
  ValeursP[0].Texte = LaSource[source].CanalNom[canal];
  ValeursP[1].Texte = LaSource[source].NomSoutir[canal];
  ValeursP[2].Texte = LaSource[source].NomInject[canal];
  int C = source * 3 + canal;
  ValeursP[4].Texte = String(PuissanceS[C]);
  ValeursP[5].Texte = String(PuissanceI[C]);
  ValeursP[7].Texte = String(EnergieJour_Soutiree[C]);
  ValeursP[8].Texte = String(EnergieJour_Injectee[C]);
}
void AffectationActions(int iAct) { // Valeurs du tableau des Actionneurs
  EtatActs[0].Texte = BlocsActions[iAct].Nom;
  EtatActs[3].Texte = String(100 - Retard[iAct]) + "%";
  EtatActs[4].Texte = HeureHMN(BlocsActions[iAct].Hequiv);
  EtatActs[5].Texte = (BlocsActions[iAct].tOnOff != 0) ? String(BlocsActions[iAct].tOnOff) + "mn" : "";
}

void Trace_Angle(int Y, int source, int canal) {
  float Angle = 0;
  int C = source * 3 + canal;
  int Puissance = PuissanceS[C] - PuissanceI[C];
  uint16_t Coul = (Puissance >= 0) ? RGB565_RED : RGB565_GREEN;
  Angle = 360 * float(Puissance) / 8000.0;
  Angle = min(float(180), Angle);
  Angle = max(float(-180), Angle);
  Angle = Angle - 90;
  int Cx = EcranW * 3.5 / 4;
  int Cy = Y + 50;
  CanvaRef->fillCircle(Cx, Cy, 40, RGB565_WHITE);
  CanvaRef->fillCircle(Cx, Cy, 38, GrisFonce);
  if (Puissance >= 0) {
    CanvaRef->fillArc(Cx, Cy, 38, 0, -90, Angle, Coul);
  } else {
    CanvaRef->fillArc(Cx, Cy, 38, 0, Angle, -90, Coul);
  }
}

void TraceTarif() {
  String Tarif[5] = {"PLEINE", "CREUSE", "BLEU", "BLANC", "ROUGE"};
  uint16_t couleur[5] = {RGB565_RED, RGB565_GREEN, RGB565_BLUE, RGB565_WHITE, RGB565_RED};
  int16_t i;
  int16_t W, H;
  W = 40;
  H = 20;
  if (LTARF != "") {
    CanvaRef->drawRect(EcranW - W * 3, EcranH - H, 3 * W - 1, H - 1, CoulSaisieBord);
    for (i = 0; i < 5; i++) {
      if (LTARF.indexOf(Tarif[i]) >= 0) {
        CanvaRef->fillRect(EcranW - W * 3 + 1, EcranH - H + 1, 3 * W - 2, H - 2, couleur[i]);
      }
    }
  }

  long lendemain = int(strtol(STGEt.c_str(), NULL, 16)) / 4;
  if (lendemain > 0) {
    CanvaRef->drawRect(EcranW - W, EcranH - H, W - 1, H - 1, CoulSaisieBord);
    CanvaRef->fillRect(EcranW - W + 1, EcranH - H + 1, W - 2, H - 2, couleur[lendemain + 1]);
  }
}

void Valeur_Trace(int xV0, int yV0, Valeur &B) {
  CanvaRef->fillRoundRect(B.X0 + xV0, B.Y0 + yV0, B.W, B.H, 8, B.CouleurFond);
  // CanvaRef->setFont(u8g2_font_10x20_tf);
  if (B.Size == 1)
    CanvaRef->setFont(u8g2_font_10x20_mf);
  if (B.Size == 2)
    CanvaRef->setFont(u8g2_font_courB24_tr);

  CanvaRef->setTextColor(B.CouleurTexte);
  int16_t x1, y1;
  uint16_t w, h;
  CanvaRef->getTextBounds(utf8ToLatin15(B.Texte), 0, 0, &x1, &y1, &w, &h);
  if (B.Pos == 0)
    PrintCentre(CanvaRef, B.Texte, xV0 + B.X0 + B.W / 2, yV0 + B.Y0 + (B.H + h) / 2 - 2, 1);
  if (B.Pos == -1)
    PrintGauche(CanvaRef, B.Texte, xV0 + B.X0 + 2, yV0 + B.Y0 + (B.H + h) / 2 - 2, 1);
  if (B.Pos == 1)
    PrintDroite(CanvaRef, B.Texte, xV0 + B.X0 + B.W - 4, yV0 + B.Y0 + (B.H + h) / 2 - 2, 1);
}
void EtatActs_Trace(int xV0, int yV0, EtatAct &B) {
  CanvaRef->fillRoundRect(B.X0 + xV0, B.Y0 + yV0, B.W, B.H, 8, B.CouleurFond);
  if (B.Size == 1)
    CanvaRef->setFont(u8g2_font_10x20_mf);
  if (B.Size == 2)
    CanvaRef->setFont(u8g2_font_courB24_tr);
  CanvaRef->setTextColor(B.CouleurTexte);
  int16_t x1, y1;
  uint16_t w, h;
  CanvaRef->getTextBounds(utf8ToLatin15(B.Texte), 0, 0, &x1, &y1, &w, &h);
  PrintCentre(CanvaRef, B.Texte, xV0 + B.X0 + B.W / 2, yV0 + B.Y0 + (B.H + h) / 2 - 2, 1);
}
