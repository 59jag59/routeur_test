#pragma once
#include <Arduino.h>





extern unsigned int MQTTRepet ;
extern unsigned long MQTTIP ;
extern unsigned int MQTTPort ;
extern String MQTTUser ;
extern String MQTTPwd ;
extern String MQTTPrefix ;  // prefix obligatoire pour l'auto-discovery entre HA et Core-Mosquitto (par défaut c'est homeassistant)
extern String MQTTPrefixEtat ;
extern String MQTTdeviceName ;
extern String TopicP ;
extern byte subMQTT ;

extern unsigned long previousMQTTenvoiMillis;
extern unsigned long previousMQTTMillis;
extern unsigned long PeriodeMQTTMillis ;



extern bool MQTT_Discovered ;

extern bool MessageMQTT_Temperature;
extern bool MessageMQTT_Pw;
extern bool MessageMQTT_GPIO;
extern bool MessageMQTT_Action;

void GestionMQTT();

