#pragma once
#include <Arduino.h>
#include "config.h"
#include "Puissance.h"
#include <ArduinoJson.h>
#include <Temperatures/Temperature.h>
#include "BlocActions.h"

#define HIST_2S_10MN 300
#define HIST_5MN_48H 600

extern EXT_RAM_BSS_ATTR int16_t tabPw_2s[NB_CANAUX_MAX][HIST_2S_10MN];  // Puissance Active: toutes les 2s sur 10mn
extern EXT_RAM_BSS_ATTR int16_t tabPva_2s[NB_CANAUX_MAX][HIST_2S_10MN];   // Puissance Apparente
extern EXT_RAM_BSS_ATTR int16_t tabTemp_2s[CANAUX_TEMPERATURE][HIST_2S_10MN];   // Température *10
extern EXT_RAM_BSS_ATTR int8_t tabOuvre_2s[BLOCS_ACTION_MAX][HIST_2S_10MN];   // Ouverture


extern EXT_RAM_BSS_ATTR int16_t tabPw_5mn[NB_CANAUX_MAX][HIST_5MN_48H];  // Puissance Active: toutes les 5mn sur 48h
extern EXT_RAM_BSS_ATTR int16_t tabPva_5mn[NB_CANAUX_MAX][HIST_5MN_48H];   // Puissance Apparente
extern EXT_RAM_BSS_ATTR int16_t tabTemp_5mn[CANAUX_TEMPERATURE][HIST_5MN_48H];   // Température *10
extern EXT_RAM_BSS_ATTR int8_t tabOuvre_5mn[BLOCS_ACTION_MAX][HIST_5MN_48H];   // Ouverture

extern int16_t IdxStock2s;
extern int16_t IdxStock5mn;

void Init_Historique();
void SauvegardeHistorique();
String SerialHistorique10mn();
String SerialHistorique48h();
void RAZ_Histo_48h();
