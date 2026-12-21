// ******************************************************
// * Informations de puissance reçue via un Broker MQTT *
// ******************************************************
#include "Sources/Source_MQTT.h"
#include "Communications/MQTT.h"
#include "Communications/comSortie.h"
#include "Ecrans/LEDs.h"
#include "Heure.h"
#include "Puissance.h"
#include "config.h"
#include <Arduino.h>


void UpdatePmqtt(int8_t source) {
  float Pw, Pva = 0, Pf = 0;
  JsonDocument doc;
  deserializeJson(doc, LaSourceVar[source].DataBrute); // JSON
  int8_t C0 = source * 3;                              // Canal de mesure
  if (doc.containsKey("Pw"))
    Pw = doc["Pw"].as<float>();

  if (doc.containsKey("Pva")) {
    PVA_Valide[C0] = true;
    Pva = doc["Pva"].as<float>();
  } else {
    PVA_Valide[C0] = false;
  }

  if (doc.containsKey("Pf"))
    Pf = doc["Pf"].as<float>();

  float deltaT = float(millis() - LaSourceVar[source].Temps_precedent) / 1000.0; // Convert to seconds

  if (Pf > 1)
    Pf = 1;
  if (Pw >= 0)

  {
    PuissanceS_inst[C0] = Pw;
    PuissanceI_inst[C0] = 0;
    if (Pf > 0.01) {
      PVAS_inst[C0] = PfloatMax(Pw / Pf);
    } else {
      PVAS_inst[C0] = Pva;
    }
    PVAI_inst[C0] = 0;
    if (LaSourceVar[source].Temps_precedent != 0 && millis() - LaSourceVar[source].Temps_dernier_msg < 60000)
      EAS_float[C0] += Pw * deltaT / 3600.0;      // Watt Hour. On ne fait pas le calcul si pas recu de mesures
    Energie_Soutiree[C0] = (long)(EAS_float[C0]); // Watt Hour,Every 40ms. Soutirée
  }

  else {
    PuissanceS_inst[C0] = 0;
    PuissanceI_inst[C0] = -Pw;
    if (Pf > 0.01) {
      PVAI_inst[C0] = PfloatMax(-Pw / Pf);
    } else {
      PVAI_inst[C0] = Pva;
    }
    PVAS_inst[C0] = 0;
    if (LaSourceVar[source].Temps_precedent != 0 && millis() - LaSourceVar[source].Temps_dernier_msg < 60000)
      EAI_float[C0] += -Pw * deltaT / 3600.0;
    Energie_Injectee[C0] = (long)(EAI_float[C0]);
  }

  Filtre_Puissance(true, C0);
  Puissance_Max(C0);
  AffectationPuissanceAuxActions(C0);

  if (millis() - LaSourceVar[source].Temps_dernier_msg < 60000)
    CalculEnergieJour(C0, true);
  LaSourceVar[source].Temps_precedent = millis();
}