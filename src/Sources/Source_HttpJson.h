#pragma once
#include <Arduino.h>

// Source de puissance : HTTP GET sur une URL retournant du JSON.
// LaSource[].Url = URL, LaSource[].JsonPath = chemin de la puissance (ex : pm1:0.apower pour {"pm1:0":{"apower":123.4}})
void LectureHttpJson(int8_t source);
