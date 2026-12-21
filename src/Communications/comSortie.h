#pragma once
#include <Arduino.h>

#define SER_BUF_SIZE 4096
extern byte pSerial1,pSerial2 ;             //Choix Pin port serie
extern int8_t RXD1 , TXD1 ;  //Port serie 1
extern int8_t RXD2 , TXD2 ;  //Port serie 2
extern HardwareSerial MySerial;





void InitGpioSerial();
void LireSerial();
void infoSerie();
void InitMessages();
void MessageCommandes();
void WebSocketSerial(String commande);

void Init_TelnetServer();
void GestionTelnet();
void SeriePrint(const String& message) ;
void SeriePrintln(const String& message);


void MyPrintf(const char *format, ...);
void StockMessagef(const char *format, ...);
void StockMessagefdansIT(const char *format, ...);
void SortiePuissance();
void SortieOuverture();

