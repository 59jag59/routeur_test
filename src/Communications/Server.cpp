// ***************
// *  WEB SERVER *
// ***************
#include "Communications/Server.h"
#include "BlocActions.h"
#include "Cartes/carte.h"
#include "Communications/WebSocket.h"
#include "config.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "BlocActions.h"
#include "Communications/G_Sheet.h"
#include "Communications/Internet.h"
#include "Communications/MQTT.h"
#include "Communications/OpenMeteo.h"
#include "Communications/TempoRTE.h"
#include "Communications/comSortie.h"
#include "Ecrans/Ecran.h"
#include "Ecrans/LEDs.h"
#include "Heure.h"
#include "Historique.h"
#include "LittleFS.h"
#include "Puissance.h"
#include "RMS_Externes.h"
#include "Sources/Source_EnphaseEnvoy.h"
#include "Sources/Source_Externe.h"
#include "Sources/Source_HomeWizard.h"
#include "Sources/Source_Linky.h"
#include "Sources/Source_MQTT.h"
#include "Sources/Source_NotDef.h"
#include "Sources/Source_ShellyEm_ProEm.h"
#include "Sources/Source_SmartG.h"
#include "Sources/Source_UxI.h"
#include "Sources/Source_UxIx2.h"
#include "Sources/Source_UxIx3.h"
#include "Stockage.h"
#include "Temperatures/Temperature.h"
#include "commonFX.h"
#include "generated/WebFiles.h" //Pages web incluses automatiquement par tools/embed_web.py
#include "Communications/RelaisIP.h"  // relais HTTP local pour les variables perso du dashboard

#include <ArduinoOTA.h> //Modification On The Air
extern int16_t LedRGB_Man[3]; //jag : couleur de la LED RGB imposee par le dashboard (Ecrans/LEDs.cpp)
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// Serveur Web
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
AsyncWebSocket wsAct("/wsAct");
AsyncWebSocket wsBrute("/wsBrute");
AsyncWebSocket wsTerminal("/wsTerminal");
static const char *PARAM_MESSAGE = "message";

String postData = "";

// Prototypes
void notFound(AsyncWebServerRequest *request);
void handleDoUpdate(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final);

void lectureCookie(AsyncWebServerRequest *request, const String &S);
void lectureCookie(AsyncWebServerRequest *request, const WebGz &page); // page embarquée gzip

// Envoi d'une ressource statique embarquée avec cache navigateur : ETag + revalidation (304 si inchangé).
// L'ETag change à chaque compilation de ce fichier (donc à chaque modification des ressources web).
// "no-cache" = le navigateur garde le fichier mais revalide à chaque fois : pas de JS périmé après une mise à jour OTA.
static const char ETAG_RESSOURCES[] = "\"" PROG_VERSION " " __DATE__ " " __TIME__ "\"";

// Envoi d'une ressource embarquée compressée en gzip (tools/embed_web.py)
static AsyncWebServerResponse *reponseGz(AsyncWebServerRequest *request, const char *type, const WebGz &f) {
  AsyncWebServerResponse *response = request->beginResponse(200, type, f.data, f.len);
  response->addHeader("Content-Encoding", "gzip");
  return response;
}

static void sendEmbeddedCached(AsyncWebServerRequest *request, const char *type, const WebGz &f) {
  AsyncWebServerResponse *response;
  if (request->hasHeader("If-None-Match") && request->header("If-None-Match").indexOf(ETAG_RESSOURCES) >= 0) {
    response = request->beginResponse(304); // Non modifié : pas de corps
  } else {
    response = reponseGz(request, type, f);
  }
  response->addHeader("ETag", ETAG_RESSOURCES);
  response->addHeader("Cache-Control", "no-cache");
  request->send(response);
}

void Init_Server() {
  // WebSocket page principale
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  // WebSocket page Actions
  wsAct.onEvent(onWsEventAct);
  server.addHandler(&wsAct);
  // WebSocket page Brute
  wsBrute.onEvent(onWsEventBrute);
  server.addHandler(&wsBrute);
  // WebSocket page Terminal
  wsTerminal.onEvent(onWsEventTerminal);
  server.addHandler(&wsTerminal);
  // Main Page
  //*********
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*"); // Add CORS header
  DefaultHeaders::Instance().addHeader("Cache-Control", "no-store");
  // "/" = dashboard builder (web/dashboard.html) s'il est embarqué, sinon l'accueil d'origine
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/html", Dashboard.len > 0 ? Dashboard : pageHtmlHome); });
  Init_RelaisIP(server); // /RelaisIP?url=http://IP-locale/... (appareils sans CORS : OpenDTU...)
  server.on("/accueil", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/html", pageHtmlHome); });
  server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "image/svg+xml", Favicon); });
  server.on("/ConfigAjax", HTTP_GET,
            [](AsyncWebServerRequest *request) { request->send(200, "application/json", SerializeConfiguration()); }); // On force envoi derriere
  server.on("/ajax_histo10mn", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "text/json", SerialHistorique10mn()); });
  server.on("/ajax_histo48h", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "text/json", SerialHistorique48h()); });

  server.on("/ajax_histoEnergie", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "text/json", HistoriqueEnergie()); });
  server.on("/AppelDonneesImmediat", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", "OK Immediat");
    envoyerPuissanceSources();
    envoyerDonneesLentes();
    envoyerBruteMessages();
    envoyerBrutesESP32();
    envoyerBruteSources();
  });                                                                    // Envoi par websocket dans 0.3s
  server.on("/ajax_data", HTTP_GET, [](AsyncWebServerRequest *request) { // Pour les routeurs de première génération
    String S = LesTemperatures();
    S = "Deb" + RS + HeureCourante() + RS + LaSource[0].Data + RS + LTARF + RS + STGEt + RS + S + RS + String(PVA_Valide[0]);
    S += GS + String(PuissanceS[0]) + RS + String(PuissanceI[0]) + RS + String(PVAS[0]) + RS + String(PVAI[0]);
    S += RS + String(EnergieJour_Soutiree[0]) + RS + String(EnergieJour_Injectee[0]) + RS + String(Energie_Soutiree[0]) + RS +
         String(Energie_Injectee[0]);
    if (LaSource[0].Data == "UxIx2" || ((LaSource[0].Data == "ShellyEm" || LaSource[0].Data == "ShellyPro") &&
                                        LaSource[0].CanalVoie[1] != 3)) { // UxIx2 ou Shelly monophasé avec 2 sondes
      S += GS + String(PuissanceS[1]) + RS + String(PuissanceI[1]) + RS + String(PVAS[1]) + RS + String(PVAI[1]);
      S += RS + String(EnergieJour_Soutiree[1]) + RS + String(EnergieJour_Injectee[1]) + RS + String(Energie_Soutiree[1]) + RS +
           String(Energie_Injectee[1]);
    } else {
      S += GS + "Fake";
    }
    // --- NOUVEAU GROUPE --- MC gestion du triphasé
    S += GS + FS + String(Tension[0]) + RS + String(Intensite[0]) + RS + String(Tension[0]) + RS + String(Intensite[0]) + RS + String(Tension[1]) +
         RS + String(Intensite[1]) + RS + String(Tension[2]) + RS + String(Intensite[2]); // Compatibilité avec routeur classique à verifier
    if (Source_data == "UxIx2" ||
        ((Source_data == "ShellyEm" || Source_data == "ShellyPro") && EnphaseSerial.toInt() != 3)) { // UxIx2 ou Shelly monophasé avec 2 sondes
      S += RS + String(Tension[1]) + RS + String(Intensite[1]);
    }
    // --- FIN ---
    S += FS + "Fin\r";
    request->send(200, "text/html", S);
  });

  server.on("/ajax_forceAction", HTTP_GET, [](AsyncWebServerRequest *request) {
    int Force = 0;
    int NumAction = 0;
    if (request->hasParam("Force")) {
      Force = request->getParam("Force")->value().toInt();
    }
    if (request->hasParam("NumAction")) {
      NumAction = request->getParam("NumAction")->value().toInt();
    }
    forceAction(NumAction, Force);
    request->send(200, "text/html", "ok force");
  });

  // Home
  server.on("/HomeCSS.css", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/css", HomeCSS); });
  server.on("/JS_Home/JS_carteGraphEnergie.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteGraphEnergie); });
  server.on("/JS_Home/JS_Home.js", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_Home); });
  server.on("/JS_Home/JS_carteGraphEnsoleillement.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteGraphEnsoleillement); });
  server.on("/JS_Home/JS_carteGraphHistorique.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteGraphHistorique); });
  server.on("/JS_Home/JS_carteJauge.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteJauge); });
  server.on("/JS_Home/JS_carteTableauOuvertures.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteTableauOuvertures); });
  server.on("/JS_Home/JS_carteTableauPuissance.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_carteTableauPuissance); });
  server.on("/ajaxNewConfHome", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(204);

    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");

    request->send(response);
  });

  server.on(
      "/ajaxNewConfHome", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        lectureCookie(request, "{\"new_configActions\":\"ok\"}");
        DeserializationError error = deserializeJson(LesZones, postData);
        postData = "";

        if (error) {
          MyPrintf("Failed to parse LesZones\n");
        }

        SauveConfig();
        LitConfig();
        Liste_des_Noms(); // Nom des autres routeurs du réseau
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });

  // ============== Page Brute ===============
  // =========================================
  server.on("/pageHtmlBrute.html", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/html", pageHtmlBrute); });
  server.on("/JS_Brute.js", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_Brute); });

  // ======== Pages paramètres ==============
  // =========================================
  server.on("/pageHtmlPara.html", HTTP_GET, [](AsyncWebServerRequest *request) {
    lectureCookie(request, pageHtmlPara);
    previousTempMillis = millis() - 120000;
  });

  server.on("/JS_Para.js", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_Para); });
  server.on("/ConfigAjax", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "application/json", SerializeConfiguration()); });

  server.on("/ParaThemeAjax", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "application/json", SerializeParaTheme()); });

  server.on("/ajaxNewConfig", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(204);

    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");

    request->send(response);
  });
  server.on(
      "/ajaxNewConfig", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        lectureCookie(request, "{\"new_config\":\"ok\"}");
        CleAccesRef = CleAcces; // Nouvelle cle d'accès ou mise à jour
        byte ESP32_Previous_Type = ESP32_Type;
        LEDinit = false;
        DeserializeConfiguration(postData);
        postData = "";

        SauveConfig();
        MyPrintf("Configuration sauvée\n");
        if (ESP32_Type != ESP32_Previous_Type) {
          delay(100);
          ESP.restart();
        }

        Init_GPIOs();
        Init_LED_OLED();
        if (Source != "Ext") {
          Source_data = Source; // Source = referente routeur
        }
        Liste_des_Noms(); // Nom des autres routeurs du réseau
        previousTempMillis = millis() - 60000;
        LastHeureRTE = -1;
        if (ESP32_Type == CARTE_ECRAN) {

          // GoPage(NumPage); ??????????
        }
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });

  // ============== Page G_Sheet ===============
  // =========================================
  server.on("/pageHtmlG_Sheet.html", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/html", pageHtmlG_Sheet); });
  server.on("/ConfigGS_Ajax", HTTP_GET,
            [](AsyncWebServerRequest *request) { request->send(200, "application/json", SerializeConfigurationGS()); }); // On force envoi derriere
  server.on("/ajaxNewConfigGS", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(204);

    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");

    request->send(response);
  });
  server.on(
      "/ajaxNewConfigGS", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        lectureCookie(request, "{\"new_config\":\"ok\"}");
        CleAccesRef = CleAcces; // Nouvelle cle d'accès ou mise à jour
        DeSerializeConfGS(postData);
        postData = "";

        SauveG_Sheet();
        MyPrintf("Configuration sauvée\n");
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });
  // ========== Pages actions ==========
  // =========================================
  server.on( // Option pour le debug avec le serveur image sur PC
      "/ajaxNewConfAction", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(204);

        response->addHeader("Access-Control-Allow-Origin", "*");
        response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        response->addHeader("Access-Control-Allow-Headers", "Content-Type");

        request->send(response);
      });
  server.on(
      "/ajaxNewConfAction", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        lectureCookie(request, "{\"new_configActions\":\"ok\"}");
        DeserializationError error = deserializeJson(LesActions, postData);
        postData = "";

        if (error)
          MyPrintf("Failed to parse LesActions\n");

        SauveConfig();
        LitConfig();
        MyPrintf("Configuration GPIO après mise à jour des actions\n");
        Init_GPIOs();
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });

  server.on( // Option pour le debug avec le serveur image sur PC
      "/ajaxNewPID", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(204);

        response->addHeader("Access-Control-Allow-Origin", "*");
        response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        response->addHeader("Access-Control-Allow-Headers", "Content-Type");

        request->send(response);
      });
  server.on(
      "/ajaxNewPID", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        JsonDocument LesNewPID; // Paramètres durant les reglages PID
        lectureCookie(request, "{\"new_configPID\":\"ok\"}");
        DeserializationError error = deserializeJson(LesNewPID, postData);
        int NumAction = LesNewPID["numAction"].as<byte>();
        BlocsActions[NumAction].P = LesNewPID["P"].as<byte>();
        BlocsActions[NumAction].I = LesNewPID["I"].as<byte>();
        BlocsActions[NumAction].D = LesNewPID["D"].as<byte>();
        BlocsActions[NumAction].PID_On = LesNewPID["PID_On"].as<bool>();
        postData = "";

        if (error) {
          MyPrintf("Failed to parse PID\n");
        }
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });
  //jag : message envoye par le dashboard (console : "msg texte") -> journal "Messages" de la page Brute.
  //   /SetMessage?Msg=texte   (200 caracteres max, retours a la ligne remplaces par des espaces,
  //   < > & neutralises car la page Brute affiche le message en HTML)
  server.on("/SetMessage", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("Msg")) {
      request->send(400, "text/plain", "Parametre Msg manquant");
      return;
    }
    String m = request->getParam("Msg")->value();
    if (m.length() > 200) m = m.substring(0, 200);
    String t = "";
    for (unsigned int i = 0; i < m.length(); i++) {
      char c = m.charAt(i);
      if (c == '<') t += "&lt;";
      else if (c == '>') t += "&gt;";
      else if (c == '&') t += "&amp;";
      else if (c == '\r' || c == '\n' || c == '\t') t += ' ';
      else t += c;
    }
    t.trim();
    if (t.length() == 0) {
      request->send(400, "text/plain", "Message vide");
      return;
    }
    StockMessagef("[Dashboard] %s", t.c_str());
    request->send(200, "text/plain", "OK");
    envoyerBruteMessages(); // affichage immediat sur la page Brute ouverte
  });

  //jag : couleur de la LED RGB (Parametres > LEDs : "RGB LED gpio 48") depuis le dashboard
  //   /SetLedRGB?R=0..255&G=0..255&B=0..255  (une, deux ou trois couleurs a la fois)
  //   /SetLedRGB?Hex=FF8800                  (les trois d'un coup)
  //   /SetLedRGB?Auto                        (la LED montre de nouveau l'etat du routeur)
  server.on("/SetLedRGB", HTTP_GET, [](AsyncWebServerRequest *request) {
    String S;
    if (request->hasParam("Auto")) {
      LedRGB_Man[0] = LedRGB_Man[1] = LedRGB_Man[2] = -1;
      S = "OK : LED RGB = etat du routeur";
    } else if (LEDgroupe != 6) {
      S = "Refus : choisir 'RGB LED gpio 48' dans Parametres (LEDs)";
    } else {
      const char *N[3] = {"R", "G", "B"};
      int16_t C[3];
      for (int k = 0; k < 3; k++) {
        C[k] = (LedRGB_Man[k] < 0) ? 0 : LedRGB_Man[k];
        if (request->hasParam(N[k]))
          C[k] = constrain(request->getParam(N[k])->value().toInt(), 0, 255);
      }
      if (request->hasParam("Hex")) {
        String H = request->getParam("Hex")->value();
        H.replace("#", "");
        long h = strtol(H.c_str(), NULL, 16);
        C[0] = (h >> 16) & 255;
        C[1] = (h >> 8) & 255;
        C[2] = h & 255;
      }
      LedRGB_Man[1] = C[1];
      LedRGB_Man[2] = C[2];
      LedRGB_Man[0] = C[0]; // en dernier : Gestion_LEDs ne lit la couleur que si R >= 0
      S = "OK : LED RGB R=" + String(C[0]) + " G=" + String(C[1]) + " B=" + String(C[2]);
    }
    request->send(200, "text/plain", S);
  });
  server.on("/SetGPIO", HTTP_GET, [](AsyncWebServerRequest *request) { // Avec un GET
    int gpio = 0;
    int out = 0;
    bool flip = false;
    bool record = false;
    String S = "Refut : gpio ";
    String Nom = "";
    if (request->hasParam("Gpio")) {
      gpio = request->getParam("Gpio")->value().toInt();
    }
    if (request->hasParam("Nom")) {
      Nom = request->getParam("Nom")->value();
    }
    if (request->hasParam("Out")) {
      out = request->getParam("Out")->value().toInt();
    }
    if (request->hasParam("Flip")) {
      flip = true;
    }
    if (request->hasParam("Record")) {
      record = true;
    }

    if (gpio >= 101 && gpio <= 110 && out >= 0 && out <= 1) {
      if (flip) {
        GPIOv[gpio - 101] = !GPIOv[gpio - 101];
      } else {
        GPIOv[gpio - 101] = (out == 1) ? true : false;
      }
      S = "OK : gpio =" + String(gpio) + " out =" + String(GPIOv[gpio - 101]);
    } else if (Nom != "") {
      for (int i = 0; i < BLOCS_CAPTEUR_MAX; i++) {
        if (BlocsCapteurs[i].NumBloc == 255)
          break;

        if (BlocsCapteurs[i].Nom == Nom) {
          int Gpio2 = BlocsCapteurs[i].Commande.toInt();

          if (flip) {
            GPIOv[Gpio2 - 101] = !GPIOv[Gpio2 - 101];
          } else {
            GPIOv[Gpio2 - 101] = (out == 1) ? true : false;
          }
          S = "OK : gpio =" + String(Gpio2) + " out =" + String(GPIOv[Gpio2 - 101]);
        }
      }
    }
    if (record) {
      SauveGPIOvirtuel();
    }
    RafraichissementsBlocsCapteurs();
    request->send(200, "text/html", S);
  });
  server.on( // Option pour le debug avec le serveur image sur PC
      "/GPIO_Set", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(204);

        response->addHeader("Access-Control-Allow-Origin", "*");
        response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        response->addHeader("Access-Control-Allow-Headers", "Content-Type");

        request->send(response);
      });
  server.on(
      "/GPIO_Set", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        JsonDocument doc; // Paramètres durant les reglages PID
        lectureCookie(request, "{\"new_GPIO\":\"ok\"}");
        AsyncWebServerResponse *response;
        response = request->beginResponse(200, "text/html", "{\"new_GPIO\":\"ok\"}");
        // CORS
        response->addHeader("Access-Control-Allow-Origin", "*");
        DeserializationError error = deserializeJson(doc, postData);
        MyPrintf("Received GPIO_Set POST%s\n", String(doc.as<String>()).c_str());
        postData = "";
        int gpio = doc["Gpio"] | -1;
        int out = doc["Out"] | 0;
        String Nom = doc["Nom"] | "";
        bool flip = doc.containsKey("Flip");
        bool record = doc.containsKey("Record");
        String S = "Refut : gpio =" + String(gpio) + " out =" + String(out);
        if (gpio >= 101 && gpio <= 110) {
          if (flip) {
            GPIOv[gpio - 101] = !GPIOv[gpio - 101];
          } else {
            if (out >= 0 && out <= 1)
              GPIOv[gpio - 101] = (out == 1) ? true : false;
          }
          S = "OK : gpio =" + String(gpio) + " out =" + String(GPIOv[gpio - 101]);
        } else if (Nom != "") {
          for (int i = 0; i < BLOCS_CAPTEUR_MAX; i++) {
            if (BlocsCapteurs[i].NumBloc == 255)
              break;

            if (BlocsCapteurs[i].Nom == Nom) {
              int Gpio2 = BlocsCapteurs[i].Commande.toInt();

              if (flip) {
                GPIOv[Gpio2 - 101] = !GPIOv[Gpio2 - 101];
              } else {
                GPIOv[Gpio2 - 101] = (out == 1) ? true : false;
              }
              S = "OK : gpio =" + String(Gpio2) + " out =" + String(GPIOv[Gpio2 - 101]);
            }
          }
        }

        if (error) {
          MyPrintf("Failed to parse GPIO_Set\n");
        } else {
          MyPrintf("%s\n", S.c_str());
          if (record)
            SauveGPIOvirtuel();
          RafraichissementsBlocsCapteurs();
        }
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });

  // DIVERS
  server.on("/CleUpdate", HTTP_GET, [](AsyncWebServerRequest *request) {
    lectureCookie(request, "");
    request->send(200, "text/html", "OKcle");
  });
  server.on("/ajaxRAZhisto", HTTP_GET, [](AsyncWebServerRequest *request) {
    Init_Historique();

    for (int8_t i = 0; i < NB_SOURCES_DEVICE_MAX; i++) {
      LaSourceVar[i].RAZ_JSY = true;
    }
    request->send(200, "text/html", "OK");
  });
  server.on("/ajax_Noms", HTTP_GET, [](AsyncWebServerRequest *request) {
    String S = "S3" + GS + RMS_NomEtatLocal; // S3 en premier puis suivant definition pour les routeurs classiques
    request->send(200, "text/html", S);
  });
  server.on("/pageHtmlTerminal.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlTerminal); });
  server.on("/pageHtmlExport.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlExport); });

  server.on("/export_file", HTTP_GET, [](AsyncWebServerRequest *request) {
    String Fichier = "/", S = "";

    if (request->hasParam("Fichier")) {
      Fichier += request->getParam("Fichier")->value();

      if (request->hasParam("Delete")) {
        LittleFS.remove(Fichier);
        request->send(200, "text/plain", "Fichier supprime");
      } else {
        File file = LittleFS.open(Fichier, "r");

        if (file && !file.isDirectory()) {
          // jag : envoi binaire sans String (un fichier .gz contient des octets 0
          // qui tronquaient la reponse -> "Failed to fetch" cote navigateur)
          AsyncResponseStream *response = request->beginResponseStream("text/csv");
          uint8_t buf[512];
          size_t n;
          while ((n = file.read(buf, sizeof(buf))) > 0) {
            response->write(buf, n);
          }
          file.close();

          String NomFichier = Fichier.substring(Fichier.lastIndexOf('/') + 1);

          response->addHeader("Content-Disposition", "attachment; filename=\"" + NomFichier + "\"");
          response->addHeader("Cache-Control", "no-store");

          request->send(response);
        } else {
          request->send(404, "text/plain", "Fichier introuvable");
        }
      }
    } else {
      request->send(400, "text/plain", "Parametre Fichier absent");
    }
  });

  server.on(
      "/import", HTTP_POST, [](AsyncWebServerRequest *request) { request->send(200, "text/plain", "Fichier reçu avec succès !"); },
      [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
        int nbOK = 0;
        if (!index) {
          MyPrintf("Upload de fichier : %s\n", String(filename).c_str());
          if (LittleFS.exists("/Temp_File.txt")) {
            LittleFS.remove("/Temp_File.txt");
          }
        }
        File file = LittleFS.open("/Temp_File.txt", FILE_APPEND);
        if (file) {
          file.write(data, len);
          file.close();
        }
        if (final) {
          MyPrintf("Upload terminé\n");
          if (filename == "Configuration.json") {
            // Verification bon fichier
            file = LittleFS.open("/Temp_File.txt", "r");

            while (file.available()) {
              String line = file.readStringUntil('\n');
              if (line.indexOf("Version") != -1)
                nbOK += 1;
              if (line.indexOf("Theme") != -1)
                nbOK += 1;
              if (line.indexOf("Source") != -1)
                nbOK += 1;
              if (line.indexOf("NbActions") != -1)
                nbOK += 1;
            }
            file.close();
          } else {
            nbOK = 4;
          }
          // Transfert dans le fichier de configuration
          if (nbOK > 3) {
            if (LittleFS.exists("/" + filename)) {
              LittleFS.remove("/" + filename);
            }
            File file = LittleFS.open("/Temp_File.txt", "r");
            File newFile = LittleFS.open("/" + filename, "w");
            // Copier les données
            while (file.available()) {
              newFile.write(file.read());
            }
            file.close();
            newFile.close();
            if (LittleFS.exists("/Temp_File.txt")) {
              LittleFS.remove("/Temp_File.txt");
            }
            MyPrintf("Fichier %s mis à jour. Faites un reset\n", String(filename).c_str());
          } else {
            MyPrintf("Erreur. Ce n'est pas un fichier de configuration.\n");
          }
        }
      });

  server.on("/ListeFile", HTTP_GET, [](AsyncWebServerRequest *request) {
    String S = "";
    File root = LittleFS.open("/");
    File file = root.openNextFile();
    while (file) {
      S += file.name() + RS + String(file.size()) + GS;
      file = root.openNextFile();
    }
    request->send(200, "text/javascript", S);
  });
  // Actions
  // *******
  server.on("/pageHtmlActions.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlActions); });
  server.on("/JS_Actions/JS_Action.js", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_Action); });
  server.on("/JS_Actions/JS_boolean.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_boolean); });
  server.on("/JS_Actions/JS_paraBloc.js", HTTP_GET,
            [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_paraBloc); });

  server.on("/ActionsAjax", HTTP_GET, [](AsyncWebServerRequest *request) {
    String S = LesTemperatures() + RS;
    for (int c = 0; c < 4; c++) {
      S += nomTemperature[c] + US;
    }
    if (ReacCACSI < 1)
      ReacCACSI = 1;
    if (FreqPWM < 5)
      FreqPWM = 500;
    S = S + RS + String(LTARFbin) + RS + String(pTriac) + RS + String(ReacCACSI) + RS + String(FreqPWM) + RS + String(ModePara) + GS;
    for (int i = 0; i < NbActions; i++) {
      // S += LesActions[i].Lire();
    }
    request->send(200, "text/html", S);
  });

  // Commun
  //*******
  server.on("/ThemeCSS.css", HTTP_GET, [](AsyncWebServerRequest *request) {
    String S = "";
    if (Theme.indexOf(".css") > 0) {
      File file = LittleFS.open("/" + Theme);
      while (file.available()) {
        char c = file.read();
        S += String(c);
      }
      file.close();
    }
    request->send(200, "text/css", S);
  });
  server.on("/CommunCSS.css", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/css", CommunCSS); });

  server.on("/JS_Commun.js", HTTP_GET, [](AsyncWebServerRequest *request) { sendEmbeddedCached(request, "text/javascript", JS_Commun); });

  // DIVERS
  //******
  server.on("/pageHtmlWifi.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlWifi); });
  server.on("/AP_ScanWifi", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "text/html", Liste_AP); });
  server.on("/AP_SetWifi_old", HTTP_GET, [](AsyncWebServerRequest *request) {
    ResetWatchDog();
    MyPrintf("Set Wifi\n");
    String NewSsid = "";
    String NewPassword = "";
    if (request->hasParam("ssid")) {
      NewSsid = request->getParam("ssid")->value();
      NewPassword = request->getParam("passe")->value();
    }
    NewSsid.trim();
    NewPassword.trim();
    MyPrintf("SSID: %s\n", NewSsid.c_str());
    MyPrintf("Password: %s\n", NewPassword.c_str());
    ssid = NewSsid;
    password = NewPassword;
    ModeReseau = 0;
    dhcpOn = 1;
    SauveConfig();
    StockMessagef("Wifi Begin : %s\n", ssid.c_str());
    WiFi.begin(ssid.c_str(), password.c_str());
    unsigned long newstartMillis = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - newstartMillis < 20000)) { // Attente connexion au Wifi
      Serial.write('!');
      Gestion_LEDs();
      MyPrintf("WiFi status: %d", WiFi.status());
      delay(300);
    }

    String S = "";
    if (WiFi.status() == WL_CONNECTED) {
      MyPrintf("IP address: ");
      String IP = WiFi.localIP().toString();
      MyPrintf("IP address: %s\n", IP.c_str());
      S = "Ok" + RS;
      S += "ESP 32 connecté avec succès au wifi : " + ssid + " avec l'adresse IP : " + IP;
      S += "<br><br> Connectez vous au wifi : " + ssid;
      S += "<br><br> Cliquez sur l'adresse : <a href='http://" + IP + "' >http://" + IP + "</a>";
    } else {
      S = "No" + RS + "ESP32 non connecté à :" + ssid + "<br>";
    }
    request->send(200, "text/html", S);
    delay(1000);
    ESP.restart();
  });

  server.on( // Option pour le debug avec le serveur image sur PC
      "/AP_SetWifi", HTTP_OPTIONS, [](AsyncWebServerRequest *request) {
        AsyncWebServerResponse *response = request->beginResponse(204);

        response->addHeader("Access-Control-Allow-Origin", "*");
        response->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        response->addHeader("Access-Control-Allow-Headers", "Content-Type");

        request->send(response);
      });
  server.on(
      "/AP_SetWifi", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        JsonDocument NewWifi; // Paramètres durant les reglages PID

        DeserializationError error = deserializeJson(NewWifi, postData);
        String NewSsid = NewWifi["ssid"].as<String>();
        String NewPassword = NewWifi["password"].as<String>();
        postData = "";
        NewSsid.trim();
        NewPassword.trim();
        MyPrintf("SSID: %s\n", NewSsid.c_str());
        MyPrintf("Password: %s\n", NewPassword.c_str());
        ssid = NewSsid;
        password = NewPassword;
        ModeReseau = 0;
        dhcpOn = 1;
        SauveConfig();
        delay(500);
        StockMessagef("Wifi Begin : %s\n", ssid.c_str());
        WiFi.begin(ssid.c_str(), password.c_str());
        unsigned long newstartMillis = millis();
        while (WiFi.status() != WL_CONNECTED && (millis() - newstartMillis < 20000)) { // Attente connexion au Wifi
          MyPrintf("!");
          Gestion_LEDs();
          MyPrintf("WiFi status: %d", WiFi.status());
          delay(300);
        }

        String S = "";
        if (WiFi.status() == WL_CONNECTED) {
          String IP = WiFi.localIP().toString();
          MyPrintf("IP address: %s\n", IP.c_str());
          S += "Ok||";
          S += "ESP 32 connecté avec succès au wifi : " + ssid + " avec l'adresse IP : " + IP;
          S += "<br><br> Connectez vous au wifi : " + ssid;
          S += "<br><br> Cliquez sur l'adresse : <a href='http://" + IP + "' >http://" + IP + "</a>";
          delay(2000);
          ESP.restart();
        } else {
          S += "No||" + String("ESP32 non connecté à :") + ssid + "<br>";
        }
        lectureCookie(request, "{\"new_Wifi\":\"" + S + "\"}");
        if (error) {
          MyPrintf("Failed to parse Wifi\n");
        }
      },
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        for (size_t i = 0; i < len; i++) {
          postData += (char)data[i];
        }
      });
  server.on("/pageHtmlHeure.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlHeure); });
  server.on("/HourUpdate", HTTP_GET, [](AsyncWebServerRequest *request) {
    String New_H = "";
    String New_J = "";
    int H_ = 0, Mn = 0;
    if (request->hasParam("Horloge")) {
      Horloge = request->getParam("Horloge")->value().toInt();
    }
    if (Horloge == 0) {
      if (request->hasParam("idxFuseau")) {
        idxFuseau = request->getParam("idxFuseau")->value().toInt();
        ntpServer = request->getParam("ntpServer")->value();
      }
    }
    SauveConfig();
    if (Horloge == 2) {
      if (request->hasParam("New_H")) {
        New_H = request->getParam("New_H")->value();
      }
      int p = New_H.indexOf(":");
      if (p > 0) {
        H_ = (New_H.substring(0, p).toInt()) % 24;
        Mn = (New_H.substring(p + 1).toInt()) % 60;
      }
      if (request->hasParam("New_J")) {
        New_J = request->getParam("New_J")->value();
      }

      struct tm t = {0};                                // toujours initialiser à 0
      t.tm_year = New_J.substring(0, 4).toInt() - 1900; // années depuis 1900
      t.tm_mon = New_J.substring(5, 7).toInt() - 1;     // mois 0–11 (octobre = 9)
      t.tm_mday = New_J.substring(8, 10).toInt();       // jour du mois
      t.tm_hour = H_;
      t.tm_min = Mn;
      t.tm_sec = 0;

      time_t now = mktime(&t);

      // 🔹 Création d’une structure timeval pour settimeofday()
      struct timeval tv = {.tv_sec = now, .tv_usec = 0};
      settimeofday(&tv, nullptr); // mise à l'heure de l’ESP32
      FormatteHeureDate();
    }
    request->send(200, "text/plain", "OKheure");
  });
  server.on("/pageHtmlOTA.html", HTTP_GET, [](AsyncWebServerRequest *request) { lectureCookie(request, pageHtmlOTA); });
  server.on(
      "/update", HTTP_POST, [](AsyncWebServerRequest *request) {},
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
        handleDoUpdate(request, filename, index, data, len, final);
      });

  server.on("/restart", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "OK Reset. Attendez.");
    Record_Data(DateAMJ, Int_Heure, Int_Minute); // Enregistre dernières données
    delay(1000);
    ESP.restart();
  });

  server.onNotFound(notFound);

  server.begin();
}

void notFound(AsyncWebServerRequest *request) { request->send(404, "text/plain", "Not found"); }
void handleDoUpdate(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len,
                    bool final) { // Mise à jour par OTA
  char progress[30];
  if (!index) {
    MyPrintf("Update\n");
    // content_len = request->contentLength();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  }

  if (Update.write(data, len) != len) {
    Update.printError(Serial);
    sprintf(progress, "Progress: %d%%\n", (Update.progress() * 100) / Update.size());
    MyPrintf("%s", progress);
  }

  if (final) {
    AsyncWebServerResponse *response = request->beginResponse(302, "text/plain", "Please wait while the device reboots");
    response->addHeader("Refresh", "20");
    response->addHeader("Location", "/");
    request->send(response);
    if (!Update.end(true)) {
      Update.printError(Serial);
    } else {
      MyPrintf("Update complete\n");
      Serial.flush();
      ESP.restart();
    }
  }
}

// Lecture du cookie CleAcces ; true si la clé reçue est la bonne
static bool CleAccesValide(AsyncWebServerRequest *request) {
  CleAcces = "";
  if (request->hasHeader("Cookie")) {
    const AsyncWebHeader *h = request->getHeader("Cookie");
    String cookies = h->value();
    int start = cookies.indexOf("CleAcces=");
    if (start > -1) {
      start += +9;
      int end = cookies.indexOf(";", start);
      if (end == -1)
        end = cookies.length();
      CleAcces = cookies.substring(start, end);
      CleAcces.trim();
    }
  }
  Serial.print("Clé accès reçue :" + CleAcces); // Pas de Telnet pour ne pas mettre le mot de passe sur le réseau
  Serial.println("  Attendue :" + CleAccesRef);
  return CleAccesRef == CleAcces;
}

// Page embarquée (gzip) protégée par la clé d'accès
void lectureCookie(AsyncWebServerRequest *request, const WebGz &page) {
  AsyncWebServerResponse *response = reponseGz(request, "text/html", CleAccesValide(request) ? page : pageHtmlCleAcces);
  response->addHeader("Access-Control-Allow-Origin", "*"); // CORS
  request->send(response);
}

// Réponse texte (JSON d'accusé de réception...) protégée par la clé d'accès
void lectureCookie(AsyncWebServerRequest *request, const String &S) {
  bool ok = CleAccesValide(request);
  if (S != "") {
    AsyncWebServerResponse *response;
    if (ok) {
      response = request->beginResponse(200, "text/html", S);
    } else {
      response = reponseGz(request, "text/html", pageHtmlCleAcces);
    }
    // CORS
    response->addHeader("Access-Control-Allow-Origin", "*");

    request->send(response);
  }
}