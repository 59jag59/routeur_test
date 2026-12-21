// ******************************************************************
// * Source de puissance via HTTP GET sur une URL retournant du JSON *
// * Le chemin JSON (ex : ENERGY.Power) donne la puissance en Watt   *
// * Positif = soutirée, négatif = injectée                          *
// ******************************************************************

#include "Sources/Source_HttpJson.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"
#include "Puissance.h"
#include "Ecrans/LEDs.h"
#include "Communications/Internet.h"
#include "Ecrans/Ecran.h"

// Équivalent de doc["p1"]["p2"]["p3"] pour un chemin "p1.p2.p3"
// Si la valeur courante est un tableau, le segment est un indice (ex : Data.0.Power)
static bool ValeurParChemin(JsonVariant v, const String &chemin, float &valeur)
{
  int debut = 0;
  while (debut <= chemin.length())
  {
    int fin = chemin.indexOf('.', debut);
    if (fin < 0)
    {
      fin = chemin.length();
    }
    String segment = chemin.substring(debut, fin);
    if (v.is<JsonArray>())
    {
      v = v[(size_t)segment.toInt()];
    }
    else
    {
      v = v[segment];
    }
    debut = fin + 1;
  }
  if (!v.is<float>() && !v.is<const char *>())
  {
    return false;
  }
  valeur = v.as<float>(); // accepte aussi un nombre entre guillemets
  return !isnan(valeur);
}

void LectureHttpJson(int8_t source)
{
  int8_t C0 = source * 3; // Canal de mesures
  PVA_Valide[C0] = false;

  String url = LaSource[source].Url;
  url.trim();
  if (url == "" || LaSource[source].JsonPath == "")
  {
    return;
  }
  if (!url.startsWith("http://"))
  {
    url = "http://" + url;
  }

  String Data = httpGetPayload(url, -1);

  if (Data == "")
  {
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, Data))
  {
    return;
  }

  float Pw;
  if (!ValeurParChemin(doc.as<JsonVariant>(), LaSource[source].JsonPath, Pw))
  {
    return;
  }

  Data.replace("<", "&lt;"); // Affichage dans la page des données brutes
  LaSourceVar[source].DataBrute = "<strong>" + LaSource[source].JsonPath + " = " + String(Pw) + " W</strong><br>" + Data;

  if (Pw >= 0)
  {
    PuissanceS_inst[C0] = Pw;
    PuissanceI_inst[C0] = 0;
  }
  else
  {
    PuissanceS_inst[C0] = 0;
    PuissanceI_inst[C0] = -Pw;
  }
  PVAS_inst[C0] = 0;
  PVAI_inst[C0] = 0;

  // Energie par intégration de la puissance (pas de compteur fourni par la source)
  unsigned long maintenant = millis();
  unsigned long dt = maintenant - LaSourceVar[source].Temps_precedent;
  if (LaSourceVar[source].Temps_precedent != 0 && dt < 60000)
  {
    if (Pw >= 0)
    {
      EAS_float[C0] += Pw * dt / 3600000.0; // Wh
    }
    else
    {
      EAI_float[C0] += -Pw * dt / 3600000.0;
    }
  }
  LaSourceVar[source].Temps_precedent = maintenant;
  Energie_Soutiree[C0] = (long)(EAS_float[C0]);
  Energie_Injectee[C0] = (long)(EAI_float[C0]);

  Filtre_Puissance(true, C0);
  Puissance_Max(C0);
  AffectationPuissanceAuxActions(C0);
  CalculEnergieJour(C0, true);
}
