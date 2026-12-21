#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// Pin definitions
#define GFX_BL 1
#define TOUCH_ADDR 0x3B
#define TOUCH_SDA 4
#define TOUCH_SCL 8
#define TOUCH_I2C_CLOCK 400000
#define TOUCH_RST_PIN 12
#define TOUCH_INT_PIN 11
#define AXS_MAX_TOUCH_NUMBER 1

// Transitions de pages (animées en rotation 1 ou 3, instantanées en 0 ou 2)
#define TRANSITION_MS 450         // glissement horizontal entre pages
#define TRANSITION_Y_MS 250       // glissement vertical (page Tableau)
#define FRAME_INTERVAL_US 33333   // 30 images/s max (16667 pour 60 images/s)

//Pages ecran
#define PAGE_TABLEAU 0
#define PAGE_GRAPH_10MN 1
#define PAGE_GRAPH_48H 2
#define PAGE_OUVRE_10MN 3
#define PAGE_OUVRE_48H 4
#define PAGE_TEMPERATURES 5
#define PAGE_MESSAGES 6
#define PAGE_GAUGES 7
#define PAGE_CLAVIER 100
#define PAGE_WIFI_LIST 101

// Paramètres écran
extern byte rotation;
extern unsigned long DurEcran;
extern int16_t EcranW, EcranH;
extern int16_t PageOld, PageActu, PageDelta, PageTotal, PageDeltaY, pageDefaut;
extern uint16_t CoulTexte, CoulFond, CoulBouton, CoulBoutFond, CoulBoutBord, CoulW, CoulWh, CoulTabTexte, CoulTabFond, CoulTabBord;
extern uint16_t CoulSaisieTexte, CoulSaisieFond, CoulSaisieBord, CoulTemp, CoulGrTexte, CoulGrFond, CoulMesFond, CoulMesTexte;
extern EXT_RAM_BSS_ATTR char MessageEcran[8192];
extern bool allumeViaGPIO;
extern unsigned long allumEcranMillis;

extern EXT_RAM_BSS_ATTR Arduino_Canvas *CanvaBase;
extern EXT_RAM_BSS_ATTR Arduino_Canvas *CanvaRef;

void Init_Ecran(void);
void Ecran_Loop();
void SetCouleurs();

void PrintCentre(Arduino_Canvas *canva, const String &S, int16_t X, int16_t Y, uint8_t Sz);
void PrintGauche(Arduino_Canvas *canva, const String &S, int16_t X, int16_t Y, uint8_t Sz);
void PrintDroite(Arduino_Canvas *canva, const String &S, int16_t X, int16_t Y, uint8_t Sz);
void DrawPage();

uint16_t HSLtoRGB565(float H, float S, float L);

// Structure Boutons
struct Bouton { // pour les boutons noirs
  int16_t X0;
  int16_t Y0;
  int16_t W;
  int16_t H;
  String Texte;
};
bool Bouton_Appui(Bouton &b, int16_t x, int16_t y, Arduino_Canvas *canva);
void Bouton_Trace(Bouton &B,uint16_t colorBord, Arduino_Canvas *canva);
void AfficherRef(); // copie CanvaRef vers l'écran (memcpy + flush)
