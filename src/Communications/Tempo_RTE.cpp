// *******************************************************
// * Recherche Info Tempo RTE pour les sources non Linky *
// *******************************************************
#include "BlocActions.h"
#include "Communications/TempoRTE.h"
#include "Communications/comSortie.h"
#include "Ecrans/Ecran.h"
#include "Heure.h"
#include "Sources/Source_Linky.h"
#include "commonFX.h"
#include "config.h"
#include <Arduino.h>
#include <WiFiClientSecure.h>

// Paramètres pour RTE
byte TempoRTEon = 0;
int LastHeureRTE = -2;
int LTARFbin = 0; // Code binaire  des tarifs
static EXT_RAM_BSS_ATTR WiFiClientSecure clientSecuRTE; 

void Call_RTE_data() {

  char buffer[MAX_SIZE_T];
  const char *adr_RTE_Host = "www.services-rte.com";
  String Host = String(adr_RTE_Host);
  String urlJSON = "/cms/open_data/v1/tempoLight";
  String RTEdata = "";
  String line = "";
  String DateRTE = "";               // an-mois-jour
  String DateRTE2 = "";              // an-mois-jour lendemain
  int Hcour = HeureCouranteDeci / 2; // Par pas de 72secondes pour faire 2 appels si un bug
  int LastH = LastHeureRTE / 2;

  // il faut éviter de questionner l'URL tempo light si on a déjà les infos qui nous intéressent...
  bool couleur_lendemain = (STGEt == "4" || STGEt == "8" || STGEt == "C");                         // true si couleur du lendemain connue
  bool couleur_jour = (LTARF == "TEMPO_BLEU" || LTARF == "TEMPO_BLANC" || LTARF == "TEMPO_ROUGE"); // true si couleur du jour connu

  // traitement du changement de couleur tempo à 6h00, avec ré-initialisation de la couleur du lendemain
  if ((Hcour == 300) && (LTARF != "") &&
      (STGEt != "")) // à 6h00 précises, la couleur tempo du lendemain devient la couleur du jour. Celle du lendemain n'est à priori pas encore connue
                     // Cela permet de continuer à fonctionner de manière nominale même si le site RTE n'est pas encore renseigné
                     // && (LTARF!="") pour ne pas passer dans cette boucle au reset si fait à 6h00 du matin...
                     // && (STGEt<>"")  pour éviter de passer plusieurs fois( 3 à 4 ) dans cette boucle à cause du Hcour/2
  {
    if (STGEt == "4")
      LTARF = "TEMPO_BLEU";
    else if (STGEt == "8")
      LTARF = "TEMPO_BLANC";
    else if (STGEt == "C")
      LTARF = "TEMPO_ROUGE";
    STGEt = "";
    couleur_lendemain = false; // on ne connait plus la couleur du lendemain. Cela forcera la lecture sur le site RTE
    if (LTARF != "" && TempoRTEon == 1 && ModeReseau == 0) {
      StockMessagef("Tempo depuis 6h00: %s, demain ? \n", LTARF.c_str());
    }
  }
  
  if ((HeureValide) && (!(couleur_lendemain && couleur_jour)) &&
      ((LastH != Hcour) && (Hcour == 302 || Hcour == 310 || Hcour == 530 || Hcour == 560 || Hcour == 600 || Hcour == 900 || Hcour == 1150) ||
       LastHeureRTE < 0)) {
    if (TempoRTEon == 1 && ModeReseau == 0) {
     
      clientSecuRTE.setInsecure(); // skip verification
      if (!clientSecuRTE.connect(adr_RTE_Host, 443, 3000)) {
        StockMessagef("Connection failed to RTE server : %s\n", Host.c_str());
        TarifRTEvalide = false;
      } else {
        TarifRTEvalide = true;
        time_t timestamp = time(NULL) - 21600; // Decallage début période couleur  RTE de 6h.
        struct tm *pTime = localtime(&timestamp);
        strftime(buffer, MAX_SIZE_T, "%Y-%m-%d", pTime);
        DateRTE = String(buffer);
        time_t timestamp2 = time(NULL) + 64800; // Decallage début période couleur  RTE de 18h pour le lendemainh.
        struct tm *pTime2 = localtime(&timestamp2);
        strftime(buffer, MAX_SIZE_T, "%Y-%m-%d", pTime2);
        DateRTE2 = String(buffer);
        MyPrintf("DateRTE: %s\n", DateRTE.c_str());
        MyPrintf("DateRTE lendemain: %s\n", DateRTE2.c_str());
        MyPrintf("%s\n", urlJSON.c_str());
        clientSecuRTE.print(String("GET ") + urlJSON + " HTTP/1.1\r\n" + "Host: " + Host + "\r\n" + "Connection: close\r\n\r\n");
        MyPrintf("Request vers RTE Envoyé\n");
        unsigned long timeout = millis();
        while (clientSecuRTE.available() == 0) {
          if (millis() - timeout > 5000) {
            StockMessagef(">>> clientSecuRTE RTE Timeout !\n");
            clientSecuRTE.stop();
            TarifRTEvalide = false;
            
            return;
          }
        }
        timeout = millis();
        // Lecture des données brutes distantes
        int fin = 0;
        while (clientSecuRTE.connected() && (millis() - timeout < 5000) && fin < 2) {
          line = clientSecuRTE.readStringUntil('\n');
          RTEdata += line;
          if (line.indexOf("}}") >= 0)
            fin = 2;
        }
        clientSecuRTE.stop();
        MyPrintf("RTEdata: %s\n", RTEdata.c_str());
        // C'est RTE qui donne la couleur
        int p = RTEdata.indexOf("\"" + DateRTE + "\"");
        int q = RTEdata.indexOf("\"" + DateRTE2 + "\"");
        if (p > 0 || q > 0) {
          String LTARFrecu = StringJson(DateRTE, RTEdata); // Remplace code du Linky
          TarifRTEvalide = true;
          if (LTARFrecu == "BLUE")
            LTARF = "TEMPO_BLEU";
          if (LTARFrecu == "WHITE")
            LTARF = "TEMPO_BLANC";
          if (LTARFrecu == "RED")
            LTARF = "TEMPO_ROUGE";
          line = "0";
          String lendemain = "NON_DEFINI";
          LTARFrecu = StringJson(DateRTE2, RTEdata);
          if (LTARFrecu.indexOf("BLUE") >= 0) {
            line = "4";
            lendemain = "TEMPO_BLEU";
          }
          if (LTARFrecu.indexOf("WHITE") >= 0) {
            line = "8";
            lendemain = "TEMPO_BLANC";
          }
          if (LTARFrecu.indexOf("RED") >= 0) {
            line = "C";
            lendemain = "TEMPO_ROUGE";
          }
          STGEt = line; // Valeur Hexa code du Linky
          StockMessagef("%s : %s | %s : %s\n", DateRTE.c_str(), LTARF.c_str(), DateRTE2.c_str(), lendemain.c_str());
          RTEdata = "";
          LastHeureRTE = HeureCouranteDeci; // Heure lecture Tempo RTE
          RafraichissementsBlocsCapteurs();
        } else {
          StockMessagef("%s : Pas de données RTE valides\n", DateRTE.c_str());
          TarifRTEvalide = false;
        }
      }
      
    } else {
      if (Source != "Linky" && Source != "Ext") {
        LTARF = "";
        STGEt = "0";
      }
    }
  }
}
