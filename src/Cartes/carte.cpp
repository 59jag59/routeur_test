#include "Cartes/carte.h"
#include "BlocActions.h"
#include "Communications/comSortie.h"
#include "Ecrans/Ecran.h"
#include "Sources/Source_UxI.h"
#include "Temperatures/Temperature.h"
#include "config.h"
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <esp_task_wdt.h>

#define W5500_CS 9
CarteType ESP32_Type = CARTE_INCONNU; // 0=Inconnu,1=Wroom S3 seul,2=Ecran 480*320,10=Ethernet T-ETH
CarteType ESP32_New_Type = CARTE_INCONNU;

const char *Modele_Carte() {

  static const char *ESP32_T[] = {"Non Défini", "Wroom seul", "Ecran 480*320 pixels", "", "", "", "", "", "", "", "Ethernet T-ETH"};

  return ESP32_T[(int)ESP32_Type];
}
void ResetWatchDog() {
  esp_task_wdt_reset();
  delay(1); // VERY VERY IMPORTANT for Watchdog Reset
}

void Init_GPIOs() {
  MyPrintf("Initialisation des GPIOs pour le modèle de carte : %s\n", Modele_Carte());
  if (ESP32_Type > CARTE_INCONNU) {
    allumeViaGPIO = false;
    for (int i = 0; i < NbActions; i++) {

      MyPrintf("Initialisation GPIO pour l'action %d sur la pin %d\n", i, BlocsActions[i].Gpio);
      BlocsActions[i].InitGpio(FreqPWM);
      Gpio[i] = BlocsActions[i].Gpio;
      OutOn[i] = BlocsActions[i].OutOn;
      OutOff[i] = BlocsActions[i].OutOff;
      MyPrintf("GPIO: %d OutOn: %d OutOff: %d\n", Gpio[i], OutOn[i], OutOff[i]);
      if (Gpio[i] == GFX_BL)
        allumeViaGPIO = true; // Cas du pilotage de l'ecran via GPIO1 en sortie SSR
    }
  }
  // Triac init
  if (pTriac > 0) {
    pulseTriac = PulseT[pTriac];
    zeroCross = ZeroT[pTriac];
    pinMode(zeroCross, INPUT_PULLUP);
    pinMode(pulseTriac, OUTPUT);
    digitalWrite(pulseTriac, LOW); // Stop Triac
  }

  // LEDs traités à part
  InitGpioSerial();

  InitGpioTemperature();

  InitGpioAnalogique();
}

String ListeDesGPIOs(CarteType type) {
  String ListeGPIO = "0";
  if (type == CARTE_WROOMS3)
    ListeGPIO = "2,4,5,6,7,8,9,10,11,12,13,14,21"; // Wroom seul
  if (type == CARTE_ECRAN)
    ListeGPIO = "5,6,7,9,14,15,16,17,18,1"; // Ecran 480*320 . GPIO 1=Ecran Back Light
  if (type == CARTE_ETHERNET)
    ListeGPIO = "15,16,17,18,38,39"; // Ethernet
  return ListeGPIO;
}

void DetectionCarte() {
  // Test Carte JC3248W535
  // Bus I2C du contrôleur tactile AXS15231B
  if (ESP32_Type == CARTE_INCONNU) {
    Wire.begin(4, 8, 100000);
    delay(10);
    Wire.beginTransmission(0x3B);
    byte erreur = Wire.endTransmission();
    Wire.end();
    if (erreur == 0) {
      MyPrintf("Carte JC3248W535 détectée\n");
      ESP32_New_Type = CARTE_ECRAN;
      ESP32_Type = CARTE_ECRAN;

    } else {
      // Test si carte ETH Lite

      pinMode(W5500_CS, OUTPUT);
      digitalWrite(W5500_CS, HIGH);
      // Initialisation du SPI sur les broches de la T-ETH-Lite S3
      SPI.begin(10, 11, 12, W5500_CS);

      SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));

      digitalWrite(W5500_CS, HIGH);
      pinMode(W5500_CS, OUTPUT);

      digitalWrite(W5500_CS, LOW);

      // Adresse 0x0039 : registre VERSIONR
      SPI.transfer(0x00);
      SPI.transfer(0x39);
      SPI.transfer(0x00); // Lecture, mode VDM

      uint8_t version = SPI.transfer(0x00);

      digitalWrite(W5500_CS, HIGH);

      SPI.endTransaction();

      SPI.end();

      if (version == 0x04) {
        MyPrintf("Carte T-ETH-Lite S3 détectée\n");
        ESP32_New_Type = CARTE_ETHERNET;
        ESP32_Type = CARTE_ETHERNET;
      } else {
        digitalWrite(W5500_CS, LOW);
        delay(1); // Ensure the CS line is properly set before continuing
        MyPrintf("Carte non définie\n");
      }
    }
  }
}
// ========== Bilan Dernier Reset  ==========

void afficherCauseReset() {
  esp_reset_reason_t reason = esp_reset_reason();

  const char *Message;
  switch (reason) {
  case ESP_RST_POWERON:
    Message = "Mise sous tension";
    break;

  case ESP_RST_EXT:
    Message = "Reset externe";
    break;
  case ESP_RST_SW:
    Message = "Reset logiciel";
    break;

  case ESP_RST_PANIC:
    Message = "Exception / PANIC";
    break;

  case ESP_RST_INT_WDT:
    Message = "Watchdog interruption";
    break;

  case ESP_RST_TASK_WDT:
    Message = "Watchdog tâche";
    break;

  case ESP_RST_WDT:
    Message = "Watchdog";
    break;

  case ESP_RST_BROWNOUT:
    Message = "Brownout (tension trop faible)";
    break;

  case ESP_RST_DEEPSLEEP:
    Message = "Réveil après Deep Sleep";
    break;

  default:
    Message = "Inconnue";
    break;
  }
  StockMessagef("Cause du dernier reset : %s\n", Message);
}
//*****************
// Reset contrôlé   
//*****************
void ReseT(String MesSage) {
  MesSage = " Reset demandé " + MesSage;
  MyPrintf("%s\n", MesSage.c_str());
 
 // Record_Data(DateAMJ, MesSage, HeureCouranteDeci);  A FAIRE ?????????
  // PhDV61 On sauvegarde ici les valeurs de compteurs à sauvegarder
 // RecordEnergieEncours(DateAMJ);

  delay(4000);
  ESP.restart();
}