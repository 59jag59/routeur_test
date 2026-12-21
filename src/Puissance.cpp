#include "Puissance.h"
#include "BlocActions.h"
#include "Cartes/carte.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/LEDs.h"
#include "config.h"
#include <Arduino.h>
#include "Communications/comSortie.h"

SourcePuissance LaSource[NB_SOURCES_DEVICE_MAX];
SourceVariable LaSourceVar[NB_SOURCES_DEVICE_MAX];
// 3 canaux par device
float Tension[NB_CANAUX_MAX], Intensite[NB_CANAUX_MAX], PowerFactor[NB_CANAUX_MAX], Frequence_[NB_CANAUX_MAX];
long Energie_Soutiree[NB_CANAUX_MAX], Energie_Injectee[NB_CANAUX_MAX];
long EnergieJour_Soutiree[NB_CANAUX_MAX], EnergieJour_Injectee[NB_CANAUX_MAX];
long EnergieJour0_Soutiree[NB_CANAUX_MAX], EnergieJour0_Injectee[NB_CANAUX_MAX];
float PuissanceS_inst[NB_CANAUX_MAX], PuissanceI_inst[NB_CANAUX_MAX], Puissance_moy[NB_CANAUX_MAX];
float PVAS_inst[NB_CANAUX_MAX], PVAI_inst[NB_CANAUX_MAX], PVA_moy[NB_CANAUX_MAX];
int PuissanceS[NB_CANAUX_MAX], PuissanceI[NB_CANAUX_MAX];
int PuissanceS_Max[NB_CANAUX_MAX], PuissanceI_Max[NB_CANAUX_MAX];
int PVAS[NB_CANAUX_MAX], PVAI[NB_CANAUX_MAX];
double EAS_float[NB_CANAUX_MAX], EAI_float[NB_CANAUX_MAX];
bool PVA_Valide[NB_CANAUX_MAX];
int8_t NoteCanalP[NB_CANAUX_MAX];
int PactConso_M, PactProd; // Pour Enphase
long LastwhDlvdCum = 0;    // Dernière valeur cumul Wh Soutire.
long LastwhRcvdCum = 0;

bool LissageLong = false;
String EtatSources = "";

static float PmaxReseau = 36000; // Puissance Max pour eviter des débordements

void RAZ_Source_Def(int8_t source);
void RAZ_Source_Var(int8_t source);
void RAZ_CanalP(int8_t canal);

void Init_Puissance() {
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    RAZ_Source_Def(source);
    RAZ_Source_Var(source);
  }

  for (int8_t i = 0; i < NB_CANAUX_MAX; i++) {
    RAZ_CanalP(i);
  }

  LaSource[0].Type = "NotDef";
  LaSource[0].Data = "NotDef";
  LaSource[0].CanalNom[0] = "Source A Définir";
  LaSource[0].CanalVoie[0] = 0;
  LaSource[0].NomSoutir[0] = "Soutirée";
  LaSource[0].NomInject[0] = "Injectée";
  NoteCanalP[0] = 3; // Initial note for channel 0
}
void RAZ_Source_Def(int8_t source) // Définition de l'objet
{
  LaSource[source].Type = "";
  LaSource[source].Data = ""; // Format des Data des Sources de puissance externes
  LaSource[source].IP = 0;    // IP des sources externes de puissance
  LaSource[source].Port = 1;  // Port Série pour les UxIx2 etc
  LaSource[source].Url = "";  // Adresse des Json generiques
  LaSource[source].JsonPath = "";
  LaSource[source].User = ""; // jag : source Tapo
  LaSource[source].Pwd = "";
  LaSource[source].TapoPeriode = 5;
  LaSourceVar[source].Temps_dernier_msg = 0;

  for (int i = 0; i < NB_CANAUX_PAR_SOURCE; i++) {
    LaSource[source].CanalNom[i] = "";
    LaSource[source].CanalVoie[i] = -1; //-1=non affecté
    LaSource[source].NomSoutir[i] = "Conso.";
    LaSource[source].NomInject[i] = ""; // Pas d'injection par défaut
  }
}
void RAZ_Source_Var(int8_t source) // Variables de l'objet
{

  LaSourceVar[source].RAZ_JSY = false;
  LaSourceVar[source].DataBrute = "";
  LaSourceVar[source].Temps_precedent = 0;
  LaSourceVar[source].Modele = "";
  LaSourceVar[source].Profile = "";
}

void CalculEnergieJour(int8_t canal, bool A_calculer) {
  if (A_calculer) // Quand on est en externe, c'est le maître qui calcul
  {
    if (Energie_Soutiree[canal] > 0 && (Energie_Soutiree[canal] < EnergieJour0_Soutiree[canal] || EnergieJour0_Soutiree[canal] == 0)) {
      EnergieJour0_Soutiree[canal] = Energie_Soutiree[canal];
    }
    if (EnergieJour0_Soutiree[canal] > 0) {
      EnergieJour_Soutiree[canal] += Energie_Soutiree[canal] - EnergieJour0_Soutiree[canal]; // On accumule
      EnergieJour0_Soutiree[canal] = Energie_Soutiree[canal];
    }
    if (Energie_Injectee[canal] > 0 && (Energie_Injectee[canal] < EnergieJour0_Injectee[canal] || EnergieJour0_Injectee[canal] == 0)) {
      EnergieJour0_Injectee[canal] = Energie_Injectee[canal];
    }
    if (EnergieJour0_Injectee[canal]) {
      EnergieJour_Injectee[canal] += Energie_Injectee[canal] - EnergieJour0_Injectee[canal];
      EnergieJour0_Injectee[canal] = Energie_Injectee[canal];
    }
  }
  if (NoteCanalP[canal] < 3)
    NoteCanalP[canal]++;
  if (cptLEDyellow > 40) {
    cptLEDyellow = 0; // LED rouge de puissance. Puissance est arrivée
  }
}
void RAZ_Energie_Le_Matin() {
  for (int8_t canal = 0; canal < NB_CANAUX_MAX; canal++) {
    EnergieJour0_Soutiree[canal] = 0;
    EnergieJour0_Injectee[canal] = 0;
    EnergieJour_Soutiree[canal] = 0;
    EnergieJour_Injectee[canal] = 0;
    PuissanceS_Max[canal] = 0;
    PuissanceI_Max[canal] = 0;
  }
}
void Puissance_Max(int8_t canal) {
  PuissanceS_Max[canal] = max(PuissanceS_Max[canal], PuissanceS[canal]);
  PuissanceI_Max[canal] = max(PuissanceI_Max[canal], PuissanceI[canal]);
}
void Filtre_Puissance(bool Float, int8_t canal) { // Filtre RC

  if (!Float) {
    PuissanceS_inst[canal] = float(PuissanceS[canal]);
    PuissanceI_inst[canal] = float(PuissanceI[canal]);
    PVAS_inst[canal] = float(PVAS[canal]);
    PVAI_inst[canal] = float(PVAI[canal]);
  }

  if (LissageLong) {
    float A = 0.3; // Coef pour un lissage en multi-sinus et train de sinus sur les mesures de puissance courte
    float B = 0.7;
    Puissance_moy[canal] = A * (PuissanceS_inst[canal] - PuissanceI_inst[canal]) + B * Puissance_moy[canal];
    PVA_moy[canal] = A * (PVAS_inst[canal] - PVAI_inst[canal]) + B * PVA_moy[canal]; // Puissance VA affichée en entiers
  } else {
    Puissance_moy[canal] = PuissanceS_inst[canal] - PuissanceI_inst[canal];
    PVA_moy[canal] = (PVAS_inst[canal] - PVAI_inst[canal]);
  }

  if (Puissance_moy[canal] < 0) {
    PuissanceI[canal] = -int(Puissance_moy[canal]); // Puissance Watt affichée en entier
    PuissanceS[canal] = 0;
  } else {
    PuissanceS[canal] = int(Puissance_moy[canal]);
    PuissanceI[canal] = 0;
  }

  if (PVA_moy[canal] < 0) {
    PVAI[canal] = -int(PVA_moy[canal]);
    PVAS[canal] = 0;
  } else {
    PVAS[canal] = int(PVA_moy[canal]);
    PVAI[canal] = 0;
  }
}
//*************
//* Test Pmax *
//*************
float PfloatMax(float Pin) { return constrain(Pin, float(-1.0F * PmaxReseau), float(PmaxReseau)); }

int PintMax(int Pin) { return constrain(Pin, int(-1 * PmaxReseau), int(PmaxReseau)); }

//=== Remplissage tableau des Sorties des blocs de puissance pour les Actions=======
void AffectationPuissanceAuxActions(int8_t canal) {
  for (int i = 0; i < BLOCS_CAPTEUR_MAX; i++) {
    if (BlocsCapteurs[i].NumBloc != 255) {

      if (BlocsCapteurs[i].type == "puissance") {
        int bloc = BlocsCapteurs[i].NumBloc;
        if (BlocsCapteurs[i].value == "P" + String(canal)) {
          SortieNum0[bloc] = Puissance_moy[canal]; // Valeur soutirée - Injectée
          SortieValide[bloc] = true;
        }
      }
    } else {
      break; // On sort si on a plus de bloc capteur
    }
  }
}
// ========== Suivi de la note des sources ==========
void SurveillanceSource() { // Pour surveiller qu'une source ne s'arrete pas
  bool PuissanceRecue = false;
  String OK = "";
  int8_t C0;
  bool EtatSource = false;
  for (int i = 0; i < NB_CANAUX_MAX; i++) {
    if (NoteCanalP[i] > 0) {
      NoteCanalP[i]--;
    } else {
      RAZ_CanalP(i);
    }
  }
  for (int8_t source = 0; source < NB_SOURCES_DEVICE_MAX; source++) {
    if (LaSource[source].Type != "") {
      C0 = source * 3;
      EtatSource = false;
      for (int8_t canal = C0; canal < C0 + NB_CANAUX_PAR_SOURCE; canal++) {
        if (NoteCanalP[canal] > 0) {
          PuissanceRecue = true;
          EtatSource = true;
        }
      }
      if (EtatSource) {
        OK += LaSource[source].Type + ":✅ ";
      } else {
        RAZ_Source_Var(source);
        OK += LaSource[source].Type + ":⚠️ ";
      }

    } else {
      RAZ_Source_Var(source);
    }
  }
  if (PuissanceRecue) {
    ResetWatchDog();
    MyPrintf("Etat source(s) : %s\n" , OK.c_str());
    ValidToLED();
    EtatSources = OK;
  } else {
    MyPrintf("PAS DE SOURCE DE PUISSANCE \n");
    delay(2000);
    ESP.restart();
  }
}

void RAZ_CanalP(int8_t canal) {
  NoteCanalP[canal] = 0;
  Puissance_moy[canal] = 0;
  PVA_moy[canal] = 0;
  PuissanceS_inst[canal] = 0;
  PuissanceI_inst[canal] = 0;
  PVAS_inst[canal] = 0;
  PVAI_inst[canal] = 0;
  PVA_moy[canal] = 0;
  PuissanceS[canal] = 0;
  PuissanceI[canal] = 0;
  PuissanceS_Max[canal] = 0;
  PuissanceI_Max[canal] = 0;
  PVAS[canal] = 0;
  PVAI[canal] = 0;
  PowerFactor[canal] = 1.0;
  EAS_float[canal] = 0;
  EAI_float[canal] = 0;
  EnergieJour_Soutiree[canal] = 0;
  EnergieJour_Injectee[canal] = 0;
  EnergieJour0_Soutiree[canal] = 0;
  EnergieJour0_Injectee[canal] = 0;
  PVA_Valide[canal] = false;
  for (int i = 0; i < BLOCS_CAPTEUR_MAX; i++) {
    if (BlocsCapteurs[i].NumBloc != 255) {

      if (BlocsCapteurs[i].type == "puissance") {
        int bloc = BlocsCapteurs[i].NumBloc;
        if (BlocsCapteurs[i].value == "P" + String(canal)) {
          SortieNum0[bloc] = 0; // Valeur soutirée - Injectée
          SortieValide[bloc] = false;
        }
      }
    } else {
      break; // On sort si on a plus de bloc capteur
    }
  }
}