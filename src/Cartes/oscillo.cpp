//Aquisition rapide
#include "Arduino.h"
#include "Cartes/oscillo.h"
#include "Communications/comSortie.h"

#include "soc/gpio_struct.h"

#define NB_ECHANTILLONS 200

uint8_t Oscillo[NB_ECHANTILLONS];
uint8_t LookPin;
uint16_t LookPeriode = 0;

// Lecture directe du niveau physique du GPIO
uint8_t LireGPIOrapide(uint8_t pin) {
   if (pin < 32)
    return (GPIO.in >> pin) & 1;
  else if (pin < 49)
    return (GPIO.in1.val >> (pin - 32)) & 1;
  return 0;
}

//Capture etat GPIO
bool CaptureRapide(uint8_t pin, uint16_t periodeUs = 2) {
  // Acquisition
  uint32_t prochain = micros();
  for (int i = 0; i < NB_ECHANTILLONS; i++) {
    while ((int32_t)(micros() - prochain) < 0);
    Oscillo[i] = LireGPIOrapide(pin);
    prochain += periodeUs;
  }
  return true;
}

 
void EnvoieOscillo() {

  String resultat;
  resultat.reserve(NB_ECHANTILLONS *3+10);
  for (int i = 0; i < NB_ECHANTILLONS; i++) {
    resultat += Oscillo[i] ? "█" : "_";
  }
  MyPrintf("%s\n", resultat.c_str());
  resultat="";
  String VinBlanc="\u00B5s.......................";
  if (LookPeriode>=1000){
    VinBlanc="ms........................";
    LookPeriode=LookPeriode/1000;
  }
  for (int i = 0; i < NB_ECHANTILLONS; i=i+20) {
    String N="|" + String(i*LookPeriode)+VinBlanc;
    resultat += N.substring(0,20);
  }
  MyPrintf("%s\n", resultat.c_str());
}

void handleOscillo() {
  if (LookPeriode > 0) {
    if (LookPeriode>20000) LookPeriode=20000;
    MyPrintf("Lancement capture GPIO : %d  Echantillonnage : %d \u00B5s\n", LookPin, LookPeriode);
    MyPrintf("(Attention, les captures perturbent le fonctionnement du routeur)\n");
    if (CaptureRapide(LookPin, LookPeriode)) {
      EnvoieOscillo();
    } else {
      MyPrintf("Erreur Oscillo\n");
    }
    LookPeriode = 0;
  } 
}