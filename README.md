# RMS S3 – version 59jag (basée sur la V1.00-beta.29 d'André Buhart, F1ATB)

Firmware de routeur solaire pour ESP32-S3, version modifiée par **59jag** à partir du
**RMS S3 V1.00-beta.29** d'**André Buhart (F1ATB)**, auteur du projet d'origine : https://f1atb.fr

Version affichée par le routeur : **V1.00-beta.29/59jag** (fixée dans `src/main.cpp`, `VERSION_JAG`).

## Ce que cette version ajoute à la beta.29 d'André

- **Dashboard** sur `/` (`web/dashboard.html`), l'accueil d'origine reste sur `/accueil`
  - à la première ouverture dans un navigateur : groupe « Info » (puissances en direct, WiFi, ESP32, autres infos)
  - éditeur de widgets (jauges, courbes, texte riche avec attributs `#`, schéma de flux d'énergie, météo, Tempo…)
  - tutoriels pas à pas intégrés (Info, Météo, Courbes puissance, Schéma flux, Tempo, Style…)
  - la disposition est enregistrée dans le navigateur (localStorage)
- **Page Actions** : fils déplaçables (poignées sur les segments, aimant pour revenir en place), coins arrondis,
  ponts aux croisements ; le tracé est enregistré avec le fil (champ `pts`) ; capteurs Lever / Coucher du soleil
- **IPv6** : activé en WiFi et en Ethernet ; adresses IPv6 du routeur (lien local `fe80::…` et globale)
  affichées dans la page Données brutes et dans le dashboard ; le dashboard accepte une adresse
  de routeur IPv6 entre crochets (`http://[2001:db8::1]`)
- **Sources et liaisons** : source Tapo, relais IP, données Esp / Soleil vers le dashboard
- **Écran** : transitions rapides, avec les fonctions d'André (pageDefaut / DrawPage / rétro-éclairage par SSR)

## Compiler

1. Ouvrir ce dossier dans VS Code avec l'extension PlatformIO.
2. Build, puis Upload.

- `platformio.ini` fixe la plateforme `espressif32 @ 8.0.0` et compile avec `-g0`
  (moins de mémoire nécessaire pendant la compilation).
- Les pages du dossier `web/` sont compressées et intégrées au firmware à chaque compilation
  (`tools/embed_web.py` → `src/generated/WebFiles.h`).
- Le `.bin` prend le nom de la version de `src/main.cpp` (`tools/extra_script.py`) :
  `RMS_S3_F1ATB_V1.00-beta.29-59jag.bin` et `..._merged.bin` (image complète 16 Mo).

## Origine

Le code d'origine, sa conception et sa documentation sont d'André Buhart (F1ATB) : https://f1atb.fr
Cette version en est une modification personnelle ; pour la version officielle, voir le site d'André.
