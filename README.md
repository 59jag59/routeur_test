# RMS S3 – version 59jag (basée sur la V1.00-beta.29 d'André Buhart, F1ATB)

Firmware de routeur solaire pour ESP32-S3, version modifiée par **59jag** à partir du
**RMS S3 V1.00-beta.29** d'**André Buhart (F1ATB)**, auteur du projet d'origine : https://f1atb.fr

Version affichée par le routeur : **V1.00-beta.29/59jag** (fixée dans `src/main.cpp`, `VERSION_JAG`).

## Ce que cette version ajoute à la beta.29 d'André

- **Dashboard** sur `/` (`web/dashboard.html`), l'accueil d'origine reste sur `/accueil`
  - **démo en ligne sans routeur** (valeurs simulées) : voir « Essayer le dashboard sans routeur »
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
- **Pages web compressées en gzip** : 73 % de données en moins à transférer, voir plus bas
- **Écran** : transitions rapides, avec les fonctions d'André (pageDefaut / DrawPage / rétro-éclairage par SSR)

## Essayer le dashboard sans routeur

**Démo en ligne : https://59jag59.github.io/routeur_test/demo/dashboardtest.html**

`demo/dashboardtest.html` est le dashboard complet avec un **routeur RMS S3 simulé** à l'intérieur :
pas besoin d'ESP32, il suffit d'ouvrir la page dans un navigateur (PC, tablette ou smartphone).

- Les valeurs sont simulées et bougent en direct : midi ensoleillé avec passages nuageux, appareils
  qui s'allument, routage du chauffe-eau, injection et soutirage, ballon, Tempo, WiFi, ESP32… ainsi
  qu'un second routeur (« Garage ») qui pilote une batterie.
- Les historiques (10 min, 48 h, énergie sur 1 an) sont générés aussi : courbes et tutoriels
  fonctionnent comme sur un vrai routeur.
- Tout est modifiable : mode édition, ajout de widgets, éditeur de schéma flux, tutoriels pas à pas,
  import / export de configuration.
- **Rien n'est enregistré dans le navigateur** : chaque ouverture repart comme un tout premier
  lancement. Pour garder une configuration, utilisez **💾 Exporter config** avant de fermer.
- Les sources d'API externes fonctionnent pour de vrai (ici la météo open-meteo).
- Les pages propres au routeur (accueil, paramètres, actions) n'existent pas dans la démo.

Pour l'héberger ailleurs, par exemple sur **Netlify** : le fichier `netlify.toml` est prêt
(dossier publié : `demo`, la racine du site ouvre directement la démo). Sur app.netlify.com :
*Add new site → Import an existing project → GitHub → routeur_test → Deploy*. On peut aussi
glisser-déposer le dossier `demo` sur https://app.netlify.com/drop.

## Pages compressées : transfert plus rapide, mémoire économisée

Toutes les pages web du routeur (HTML, JavaScript, CSS du dossier `web/`) sont compressées en gzip
**au moment de la compilation** par `tools/embed_web.py`, puis rangées telles quelles dans le
firmware. Le routeur les envoie compressées avec l'en-tête `Content-Encoding: gzip`, et c'est le
navigateur qui les décompresse.

| | Taille d'origine | Compressé (gzip) | Gain |
|---|---:|---:|---:|
| `dashboard.html` | 781 Ko | 224 Ko | −71 % |
| Les 29 fichiers de `web/` | 1 155 Ko | 314 Ko | −73 % |

- **Transfert plus rapide** : environ 3,7 fois moins de données passent par le WiFi, donc les pages
  s'ouvrent plus vite, surtout le dashboard, et l'ESP32 est occupé moins longtemps par chaque envoi.
- **Mémoire économisée** : environ 840 Ko de flash gagnés dans le firmware. Les fichiers sont envoyés
  directement depuis la flash, sans être décompressés ni recopiés par l'ESP32.
- **Encore moins aux visites suivantes** : chaque fichier porte une étiquette de version (`ETag`).
  Le navigateur garde sa copie et le routeur répond simplement « pas modifié » (304) tant que le
  firmware n'a pas changé. Après une mise à jour OTA, la nouvelle version est rechargée automatiquement.
- **Rien à faire** : on modifie les fichiers de `web/` normalement, la compression est refaite à
  chaque compilation (et seulement si un fichier a changé).

## Le dashboard en images

Les captures ci-dessous ont été faites avec un routeur simulé : les valeurs, noms d'actions et
réseaux affichés sont des exemples.

### Affichage et édition

<table>
<tr>
<td align="center"><img src="docs/images/premier_lancement.png" width="230"><br><b>Premier lancement</b><br>groupe « Info » installé d'office</td>
<td align="center"><img src="docs/images/mode_edition.png" width="230"><br><b>Mode édition</b><br>déplacer, redimensionner, grouper</td>
<td align="center"><img src="docs/images/reglages_widget.png" width="230"><br><b>Réglages d'un widget</b><br>source, style, texte riche <code>#</code></td>
</tr>
<tr>
<td align="center"><img src="docs/images/menu_tutoriels.png" width="230"><br><b>Tutoriels pas à pas</b><br>le dashboard se construit sous vos yeux</td>
<td align="center"><img src="docs/images/editeur_schema.png" width="230"><br><b>Éditeur de schéma flux</b><br>composants, liaisons, parcours</td>
<td align="center">
<b>Formats d'affichage</b><br><br>
une disposition par format :<br>smartphone, tablette, PC<br><br>
fond, couleurs, titres,<br>z-index, groupes repliables<br><br>
données du routeur en direct,<br>météo, Tempo, sources HTTP
</td>
</tr>
</table>

### Exemples réalisés avec les tutoriels

<table>
<tr>
<td align="center"><img src="docs/images/tuto_texte.png" width="260"><br><b>Info</b> : puissances, WiFi, ESP32</td>
<td align="center"><img src="docs/images/tuto_meteo.png" width="260"><br><b>Météo</b> : ciel, irradiance, températures</td>
<td align="center"><img src="docs/images/tuto_courbes.png" width="260"><br><b>Courbes puissance</b> : 10 min et 50 h</td>
</tr>
<tr>
<td align="center"><img src="docs/images/tuto_schema.png" width="260"><br><b>Schéma flux</b> : flux d'énergie animés</td>
<td align="center"><img src="docs/images/tuto_action.png" width="260"><br><b>Action pilotée</b> : forçage, ouverture</td>
<td align="center"><img src="docs/images/tuto_style.png" width="260"><br><b>Style du texte</b> : attributs <code>#</code></td>
</tr>
<tr>
<td align="center"><img src="docs/images/tuto_tableau.png" width="260"><br><b>Tableau puissances</b></td>
<td align="center"><img src="docs/images/tuto_tempo.png" width="260"><br><b>Tempo</b> : jours restants</td>
<td align="center"><img src="docs/images/tuto_led.png" width="260"><br><b>LED RGB</b> : curseurs de commande</td>
</tr>
<tr>
<td align="center"><img src="docs/images/tuto_couleurtempo.png" width="200"><br><b>Couleur Tempo</b> : aujourd'hui / demain</td>
<td></td><td></td>
</tr>
</table>

### Types de widgets

<table>
<tr>
<td align="center"><img src="docs/images/widget_value.png" width="200"><br>Valeur</td>
<td align="center"><img src="docs/images/widget_gauge.png" width="200"><br>Cadran / thermomètre</td>
<td align="center"><img src="docs/images/widget_solidgauge.png" width="200"><br>Jauge solide</td>
<td align="center"><img src="docs/images/widget_progressbar.png" width="200"><br>Barre de progression</td>
</tr>
<tr>
<td align="center"><img src="docs/images/widget_line.png" width="200"><br>Courbe</td>
<td align="center"><img src="docs/images/widget_spline.png" width="200"><br>Courbe lissée</td>
<td align="center"><img src="docs/images/widget_area.png" width="200"><br>Aires</td>
<td align="center"><img src="docs/images/widget_column.png" width="200"><br>Histogramme</td>
</tr>
<tr>
<td align="center"><img src="docs/images/widget_pie.png" width="200"><br>Camembert</td>
<td align="center"><img src="docs/images/widget_icon.png" width="160"><br>Icône</td>
<td align="center"><img src="docs/images/widget_shape.png" width="200"><br>Forme</td>
<td align="center"><img src="docs/images/widget_console.png" width="200"><br>Console debug</td>
</tr>
<tr>
<td align="center"><img src="docs/images/widget_button.png" width="200"><br>Bouton (commande)</td>
<td align="center"><img src="docs/images/widget_toggle.png" width="200"><br>Interrupteur ON/OFF</td>
<td align="center"><img src="docs/images/widget_iconbtn.png" width="160"><br>Bouton icône</td>
<td align="center"><img src="docs/images/widget_slider.png" width="200"><br>Curseur</td>
</tr>
<tr>
<td align="center"><img src="docs/images/widget_select.png" width="200"><br>Sélecteur</td>
<td align="center"><img src="docs/images/widget_radio.png" width="200"><br>Boutons radio</td>
<td align="center"><img src="docs/images/widget_input.png" width="200"><br>Saisie</td>
<td align="center">aussi : <b>Texte</b> riche, <b>Image</b>,<br><b>Météo</b>, <b>Schéma flux</b>,<br><b>Groupe</b> (panneau),<br>Heatmap et Sankey (démo)</td>
</tr>
</table>

## Exemple : un tableau de bord solaire

<img src="docs/images/exemple_solaire.png" width="760">

Ce tableau de bord est **un exemple, pas un modèle imposé** : tout se règle dans le dashboard,
sans recompiler. C'est aussi lui qu'affiche la démo en ligne, avec une disposition pour smartphone,
tablette et PC. Pour l'essayer : menu ☰ → **📂 Importer config** → `docs/exemples/solaire.json`
(l'import remplace la configuration affichée : exportez d'abord la vôtre avec **💾 Exporter config**).

- **Votre propre image** : dans l'éditeur de schéma flux, importez une photo ou un dessin de votre
  maison et posez-la comme composant. La maison de l'exemple est un dessin original
  (`docs/exemples/maison_exemple.png`) ; remplacez-la par la vôtre.
- **Votre propre schéma** : ajoutez, déplacez et redimensionnez les composants (compteur, chauffe-eau,
  batterie, panneaux, pompe, voiture, texte…), tracez les liaisons, choisissez couleurs, sens du flux,
  texte affiché et vitesse d'animation. Un clic sur un composant peut ouvrir un autre widget.
- **Tout est configurable** : tuiles en texte riche (`#taille #couleur #bold`, conditions
  `(Pw_Maison_I>0)?'…'`), courbes, anneau multi-valeurs (`Pw_Maison_S, Pw_Triac, Pw_Maison_I`),
  fond, positions et tailles pour téléphone, tablette et PC.
- **Données d'autres API** : une source peut appeler n'importe quelle API HTTP qui répond en JSON
  ou en texte, et en extraire des variables (chemin JSON ou expression régulière). Ici, l'API
  gratuite open-meteo donne `ext_temp`, `ext_nuages` et `ext_vent`, utilisées dans le bandeau du bas
  comme n'importe quelle valeur du routeur. Changez la latitude et la longitude dans
  **Sources de données** pour votre ville.

Les valeurs de la capture sont simulées. La batterie vient d'un second routeur (`RMS1_…`) : sans
routeur externe, supprimez cette liaison ou remplacez la clé par une des vôtres.

## Page Actions : fils déplaçables

<img src="docs/images/page_actions_fils.png" width="760">

Un appui sur un fil le sélectionne : une poignée apparaît au centre de chaque segment. Un segment
vertical se déplace à gauche ou à droite, un segment horizontal en haut ou en bas ; il revient
exactement à sa place d'origine grâce à un aimant. Les coins sont arrondis, et un petit pont montre
quel fil passe par-dessus l'autre. « ↺ Tracé automatique » remet le tracé d'origine.

## Firmware compilé

`bin/RMS_S3_F1ATB_V1.00-beta.29-59jag.bin` : firmware prêt à l'emploi (application seule, environ 2 Mo),
compilé depuis ces sources. Il sert à **mettre à jour un routeur RMS S3 déjà installé** par sa page
de mise à jour OTA. Il ne contient ni bootloader ni table de partitions : pour un ESP32-S3 neuf,
installer d'abord le routeur selon la méthode d'André (https://f1atb.fr), ou compiler et téléverser
ce projet avec PlatformIO. Ce binaire contient le dashboard série 400 ; l'anneau multi-valeurs de
l'exemple solaire demande la série 401 ou plus (`web/dashboard.html`, actuellement série 402),
il faut donc recompiler pour l'avoir.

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
