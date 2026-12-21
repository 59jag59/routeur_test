#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>


void PageTableau();
void PageTableauLive();
void PageTableauLiveDY(int16_t DeltaTouchY,int16_t Tx, int16_t Ty);
// Structure Affichage valeurs
struct Valeur
{ // pour les boutons noirs
    int16_t X0;
    int16_t Y0;
    int16_t W;
    int16_t H;
    String Texte;
    uint16_t CouleurTexte;
    uint16_t CouleurFond;
    int16_t Pos;
    int16_t Size;

};
struct EtatAct
{ // pour les boutons noirs
    int16_t X0;
    int16_t Y0;
    int16_t W;
    int16_t H;
    String Texte;
    uint16_t CouleurTexte;
    uint16_t CouleurFond;
    int16_t Size;
};