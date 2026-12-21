#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
void envoyerDonnees_G_Sheet();
void SauveG_Sheet();
void LitG_Sheet();
void DeSerializeConfGS(String Json);
String SerializeConfigurationGS();
