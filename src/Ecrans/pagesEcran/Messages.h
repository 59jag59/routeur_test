#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>



void PageMessages();
void PageMessagesLive();
void PageMessagesLiveDY(int16_t DeltaTouchY, int16_t Tx, int16_t Ty);
void PageMessagesForce();
void Ec_Printf(const char *buf);
