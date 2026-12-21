#pragma once
#include <Arduino.h>

// jag : source de puissance = prise connectee Tapo P110 (protocole local KLAP, sans cloud)
// LaSource[].IP = IP fixe de la prise, LaSource[].User / .Pwd = identifiants du compte Tapo
// LaSource[].TapoPeriode = periode de lecture en secondes (2 a 3600)
// Les prises sont interrogees par une tache separee (TacheTapo) : une prise lente ou
// hors ligne ne retarde jamais la lecture des autres sources (Shelly, UxI...).
// La P110 ne mesure que la consommation (pas le sens du courant) : pas d'injection.
void LectureTapo(int8_t source);
