# Tourelle laser pour chat

Tourelle pan/tilt posée en haut d'un meuble (~2 m) pour faire jouer un chat avec un point laser.
ESP32-C6 Super Mini, deux micro-servos, un module laser, huit pièces imprimées.

Deux firmwares au choix, pour le même matériel :

| | Dossier | Pour qui |
|---|---|---|
| **Autonome** | [firmware/autonome](firmware/autonome) | Sans domotique : interface web embarquée, programmes horaires, mises à jour automatiques depuis ce dépôt |
| **ESPHome** | [firmware/esphome](firmware/esphome) | Intégration à Home Assistant |

Contenu du dépôt :

- [impression/tourelle-laser.3mf](impression/tourelle-laser.3mf) : les pièces à imprimer (Bambu P1S, PLA, sans supports)
- [firmware/autonome](firmware/autonome) : firmware autonome (Arduino + PlatformIO)
- [firmware/esphome](firmware/esphome) : configuration ESPHome
- [.github/workflows](.github/workflows) : compilation et publication des versions du firmware autonome

> Rien de tout ceci n'a encore été imprimé ni monté : les ajustements listés plus bas sont à
> essayer sur la première impression. Fais vérifier le montage par quelqu'un de compétent avant
> de l'utiliser, en particulier la tenue sur le meuble et l'usage du laser.

## 1. Principe

Pan-tilt classique, **entièrement au-dessus du meuble** : rien ne descend devant la dernière étagère.

- **Socle** bas (62 × 66 mm, 32 mm de haut) posé au ras du bord avant du meuble. Le servo de pan est debout dedans, axe vers le haut.
- Un **petit nez rond** (28,6 mm de large) dépasse du bord de 19 mm, au niveau du socle. C'est lui qui permet au
  faisceau d'atteindre le sol sur les côtés.
- Une **fourche** pivote sur le socle (pan, ±90°). Une **tête** s'incline entre ses bras (tilt, de −90° = à la
  verticale vers le bas, jusqu'à +30° vers le haut).
- Le **laser est centré** sur le dessus de la tête : comportement identique à gauche et à droite.
- Hauteur totale : environ 78 mm.
- **Aucun fil visible** : ils sortent de la tête par l'axe creux du bras gauche, descendent dans un canal de ce bras
  fermé par un cache terracotta, traversent la barre de la fourche dans un conduit fermé par une languette,
  et tombent dans un puits autour du servo de pan. Chaque passage offre au moins le double de la section des fils.
- Dessous du socle plat (à coller), plus **deux trous ø4,4** dans le fond pour le visser en option.

Faisceau : il passe à la verticale (−90°) à tous les angles de pan, vérifié par tracé de rayon sur le modèle.
Tête tournée à ±90°, le bord du faisceau passe à **3,5 mm devant la face du meuble** : un plateau ou une porte
qui déborde de plus que ça le coupera dans cette position.

## 2. BOM

| Qté | Composant | Remarque |
|---|---|---|
| 1 | ESP32-C6 Super Mini | 18 × 22,5 à 24 mm, USB-C. Clips prévus pour un PCB de 18 mm de large |
| 2 | Micro servo 9 g, SG90 ou MG90S | Il en faut **deux** (pan + tilt), avec leurs palonniers et vis |
| 1 | Module laser rouge 650 nm, tête cuivre ø6 × 10,5 mm, 3 V | Celui de l'annonce. Classe 3R (~5 mW), voir § 9 |
| 3 | Inserts laiton M3 à poser à chaud, ~4,6 mm de diamètre extérieur, 4 à 5,7 mm de long | Fermeture de la tête (alésages ø4,1, paramètre 4,0 à 4,6) |
| 3 | Vis M3 × 8 à tête cylindrique six pans creux | Fermeture de la tête, clé de 2,5 mm |
| – | Adhésif double face au choix, **ou** 2 vis à bois à tête ronde ø3,5–4 mm | Fixation sous le socle. **Indispensable**, voir § 9 |
| – | Fil souple 28–30 AWG (~40 cm), gaine thermo 1,5–2 mm | Rallonge des deux fils du laser à ~20 cm |
| 1 | Chargeur USB 5 V 2 A + câble USB-C | Un port USB de box/TV est trop faible pour les servos |
| ~59 g | PLA anthracite + ~2 g de PLA terracotta | |

Volontairement absents : transistor, résistance, condensateur. Le laser est piloté directement par la broche.
Si l'ESP redémarre pendant les mouvements rapides, et seulement dans ce cas, ajouter un condensateur
de 470 à 1000 µF entre 5V et GND.

### Choix des servos (rapide et silencieux)

- La charge est quasi nulle : n'importe quel 9 g atteint ~500 °/s, déjà très vif pour un chat.
- Le firmware **coupe le signal 0,6 s après chaque arrêt** : silence complet au repos.
- Entre tes deux stocks, **commence par les SG90** : pignons nylon, en général plus discrets que les
  pignons métal des MG90S. Garde les MG90S si les SG90 ont trop de jeu.
- Plus silencieux encore : un servo numérique 9 g de marque. Je n'ai pas pu vérifier de référence précise,
  donc à valider avant achat ; les logements suivent la cote SG90/MG90S.

### Dimensions retenues

| Composant | Cotes utilisées |
|---|---|
| SG90 / MG90S | corps 22,8 × 12,2 × 22,7 mm ; oreilles 32,3 mm de large, 2,5 d'épaisseur, à 15,9 du fond ; trous ø2 à 27,8 d'entraxe ; axe à 5,9 d'une extrémité ; ~31 mm de haut avec l'axe |
| ESP32-C6 Super Mini | 18 × 22,5 à 24 mm selon les fabricants, ~5 mm d'épaisseur |
| Laser | cylindre laiton ø6 × 10,5 mm + petit circuit à l'arrière, berceau de 6,2 mm |

## 3. Câblage

Tout se soude **sur l'établi, avant montage** : le faisceau complet se pose ensuite d'un bloc dans les pièces.

```
USB-C ── ESP32-C6 Super Mini
           5V  ──┬── fil rouge servo pan
                 └── fil rouge servo tilt
           GND ──┬── fil marron servo pan
                 ├── fil marron servo tilt
                 └── fil bleu du laser
           GPIO18 ── fil orange servo pan
           GPIO19 ── fil orange servo tilt
           GPIO20 ── fil rouge du laser
```

- Longueurs de fil, de la carte au composant (estimées d'après le trajet, mou de rotation compris, pas mesurées
  sur un montage réel) : **servo de tilt 18 cm au moins** (garde le câble d'origine entier), **servo de pan 10 cm
  au moins**, **laser 22 cm** (à rallonger). L'excédent se love dans la baie du socle.
- Avant de câbler le laser en direct, mesure son courant sous 3,3 V : jusqu'à ~20 mA, c'est bon.
  Au-delà, intercale un transistor (un IRLZ44N convient : grille sur GPIO20 avec 10 kΩ vers GND,
  source au GND, drain au fil bleu, fil rouge au 3V3).
- Les broches sont modifiables en tête du YAML (`pin_pan`, `pin_tilt`, `pin_laser`).
  Vérifie la sérigraphie de ta carte : l'ordre des pastilles varie d'un fabricant à l'autre.

## 4. Impression

Neuf pièces, sans supports dans l'orientation du 3MF : socle, collerette, couvercle, fourche, coque basse de la
tête, languette du conduit (anthracite), coque haute de la tête et axe creux avec son cache-fils (terracotta).
PLA, buse 0,4, couches 0,2, environ 62 g. Paroi la plus fine : 0,85 mm.

La tête est faite de **deux coques** séparées au niveau de l'axe du laser : tout se pose dans la coque basse,
la coque haute se visse par-dessus (3 vis M3 dans des inserts) et pince le cylindre du laser. Longueur de laser
acceptée : 12,5 à 14,5 mm hors fils (paramètre sur la coque haute, réglé à 13,5) ; alésage ø6,0, réglable de 5,9 à 6,4. L'anneau de la collerette autour du puits ne fait que 2,4 mm de large :
fragile tant qu'elle n'est pas en place.

Passages de fils, dimensionnés pour cinq fils de 1,5 mm au plus (8,8 mm² de fil) :

| Passage | Section | Remplissage |
|---|---|---|
| Fente sur le dessus de la tête (2 fils du laser) | 3,0 × 4,15 mm | 28 % |
| Derrière le servo de tilt, dans la tête | 4,15 × 12,9 mm | 17 % |
| Axe creux | ø5,6 mm | 36 % |
| Fente de l'axe vers le bras | 4,8 × 3,8 mm | 48 % |
| Canal du bras gauche, sous le cache | 5,0 × 3,8 mm | 47 % |
| Conduit dans la barre de la fourche | 5,0 × 4,0 mm | 44 % |
| Descente dans le puits | ø5,2 mm | 42 % |

Place pour le câblage dans le socle, mesurée sur le modèle : 25,6 cm³ entre le servo de pan et la carte,
21 cm³ de part et d'autre de la carte, pour environ 5 cm³ de câbles lovés et de connecteurs.

Ajustements **non vérifiés**, à essayer sur la première impression :

- pincement du laser entre les deux coques : dépend de l'alésage imprimé, ø6,0 à ajuster après un premier essai ;
- taille réelle des inserts, et tenue des trois bossages à la chaleur (parois de 1,3 à 1,5 mm au plus fin) ;
- oreilles du servo de tilt dans des rainures de 2,8 mm (0,15 mm de jeu par côté), pour des servos de 12,2 mm d'épaisseur ;
- MG90S : ajusté d'après ses cotes publiées, il ne laisse que 2 mm à côté de lui pour les fils dans la tête (4 mm pour un SG90) ;
- mise en place du servo de pan avec son câble : la fenêtre de recul n'est que de 0,6 à 0,95 mm, et le câble plié
  passe par une encoche de 5,2 × 1,15 mm dans le surplomb. Un câble plus raide ou sortant plus bas (MG90S) peut coincer ;
- parois de 0,65 à 0,7 mm autour des deux avant-trous du servo de pan : elles peuvent fendre au vissage ;
- lèvre du surplomb en porte-à-faux à plat sur 1,2 mm ;
- axe creux retenu par un bourrelet à clipser (0,15 mm par côté), peut-être trop serré ou trop lâche ;
- couvercle du socle tenu par son rebord et son poids seulement : il tombe si on retourne le socle ;
- empreintes coniques des palonniers, d'après des palonniers SG90 typiques (0,2 mm de jeu par côté,
  deux paramètres sur la fourche) : à valider par un essai d'impression de la fourche ;
- axe creux coulissant (8,4 dans 8,7 mm) et cache-fils tenu par une nervure pincée de 0,1 mm (un point de colle s'il tient mal) ;
- languette du conduit coulissante (0,15 mm de jeu par côté) ;
- fils supposés de 1,5 mm au plus ; pour du fil plus gros, paramètres `duct_w` et `duct_y` de la fourche ;
- **mou des fils dans le puits** (15 à 20 mm) pendant le pan de ±90° : calculé, pas simulé. C'est le premier point à essayer ;
- clips de la carte (PCB de 18 mm de large) ;
- collerette tenue seulement par son rebord et la fourche au-dessus.

## 5. Firmware

Les deux firmwares partagent le même brochage, les mêmes mouvements et les mêmes zones. Aucun n'a encore tourné sur du matériel.

### 5.1 Firmware autonome

Pas besoin de domotique : la tourelle sert elle-même son interface.

**Installation (une seule fois, par USB)**

**Le plus simple, sous Windows** : installe [PlatformIO Core](https://platformio.org/install/cli), branche la carte
en USB, puis double-clique sur `firmware/autonome/flasher.cmd`. Il trouve PlatformIO tout seul, compile et
téléverse. Depuis un terminal : `.\flasher`, ou `.\flasher COM11` pour imposer un port.

Le détail, si tu préfères les commandes ou si ça coince :

1. Installe [PlatformIO Core](https://platformio.org/install/cli) avec son script d'installation.
   **Le script n'ajoute pas `pio` au PATH** : sous Windows, l'exécutable est dans
   `%USERPROFILE%\.platformio\penv\Scripts\pio.exe` (sous Linux et macOS : `~/.platformio/penv/bin/pio`).
   Soit tu l'appelles par ce chemin complet, soit tu ajoutes ce dossier à ton PATH.
2. Branche la carte avec un câble USB **qui transporte les données** (beaucoup de câbles ne font que la charge).
3. Vérifie qu'elle est vue : un port « Périphérique série USB » (ou « USB JTAG/serial debug unit »), avec un
   identifiant `VID:PID=303A:1001`, doit apparaître.

   ```powershell
   & "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device list
   ```

   Si rien n'apparaît : débranche, maintiens le bouton **BOOT** de la carte, rebranche, relâche.
   Les ports « Lien série sur Bluetooth » ne sont pas la carte.
4. Compile et téléverse, depuis le dossier `firmware/autonome`. La première compilation télécharge les outils
   et dure plusieurs minutes.

   ```powershell
   & "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -t upload
   ```

   Si PlatformIO choisit le mauvais port, précise-le : ajoute `--upload-port COM5` (avec le numéro vu à l'étape 3).
5. Si tu as dû maintenir BOOT, appuie sur **RESET** (ou débranche et rebranche) une fois le téléversement terminé.
6. Pour voir ce que dit la carte au démarrage :

   ```powershell
   & "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" device monitor
   ```

**Première mise en route**

1. La tourelle crée un réseau Wi-Fi ouvert **Tourelle-Laser**. Connecte-toi dessus avec ton téléphone :
   une page s'ouvre (sinon, va sur http://192.168.4.1).
2. Choisis ton réseau, saisis le mot de passe et, si tu veux, un nom d'hôte. La tourelle redémarre.
3. Reviens sur ton réseau et ouvre **http://tourelle-laser.local** (ou le nom choisi).
4. Un **parcours de configuration** s'ouvre et te guide : calibration, vérification de la visée, zone de jeu,
   zones interdites, programmes. Il se relance depuis Réglages.

**Ce que fait l'interface**

- **Jeu** : lancer ou arrêter une session, mouvement, intensité, durée, prochain programme.
- **Manuel** : carte pan/tilt à toucher pour viser, curseurs, laser et sa puissance.
- **Zones** : polygone de la zone de jeu appris en visant (3 à 8 points), rectangle par défaut, 4 zones interdites.
- **Programmes** : jusqu'à 12, chacun avec heure, jours de la semaine, mouvement (ou « au hasard »), durée,
  intensité et retard aléatoire au départ. Un programme ne coupe jamais une session ou une calibration en cours.
- **Réglages** : calibration, extinction auto du laser, mise à jour, nom d'hôte, fuseau horaire, Wi-Fi.

**Nom d'hôte** : réglable, annoncé au routeur (DHCP) et en mDNS (`nom.local`). Minuscules, chiffres et tirets.

**Sur le téléphone** : « Ajouter à l'écran d'accueil » depuis le navigateur. Sur iPhone, l'interface s'ouvre alors
en plein écran comme une appli. Ce n'est pas une PWA installable au sens strict : il faudrait du HTTPS, qu'un
ESP sur le réseau local ne peut pas fournir proprement. Pas de mode hors ligne.

**Accès** : pas de mot de passe. Toute personne sur ton Wi-Fi peut piloter la tourelle.

**Mises à jour à distance**

- La tourelle vérifie les versions publiées sur ce dépôt deux minutes après le démarrage, puis chaque nuit vers 4 h,
  et installe toute version plus récente, jamais pendant une session.
- Réglages → Mise à jour : **Vérifier**, et **Installer maintenant** qui réinstalle même si la version est à jour.
- La connexion à GitHub est vérifiée par certificat.
- Pour publier une version : pousser une étiquette `vX.Y.Z`. Le workflow compile et crée la release.

  ```
  git tag v1.0.1
  git push origin v1.0.1
  ```

- Le dépôt d'où viennent les mises à jour est fixé à la compilation (`OTA_REPO` dans `platformio.ini`).
  Si tu dupliques le projet, mets-y le tien. **Quiconque peut publier une release sur ce dépôt peut installer
  un firmware sur les tourelles qui le suivent.**
- Une version compilée à la main (`0.0.0-dev`) ne s'écrase pas toute seule : elle signale seulement qu'une version existe.

### 5.2 Firmware ESPHome

1. Dans ESPHome (Home Assistant), crée un appareil et colle le contenu de `firmware/esphome/tourelle-laser.yaml`.
2. Ajoute dans les secrets ESPHome `tourelle_laser_api_key` (voir `firmware/esphome/secrets.yaml.example`) ;
   `wifi_ssid` et `wifi_password` s'ils n'existent pas déjà.
3. Premier flash par USB (maintenir BOOT en branchant si la carte n'est pas détectée), puis OTA.
4. Home Assistant découvre l'appareil « Tourelle laser ».

Les sections 7 et 8 décrivent les réglages tels qu'ils apparaissent dans Home Assistant ; l'interface du firmware
autonome propose les mêmes, sous les mêmes noms.

## 6. Montage

Les étapes animées sont dans l'onglet **Build it** du modèle. Aucune soudure une fois dans les pièces,
aucun fil à enfiler dans un trou fermé.

1. **Tout souder sur la table** (§ 3), après avoir flashé l'ESP32 par USB.
2. **Essayer et mettre au neutre** : tout doit répondre depuis Home Assistant. Active
   « Calibration servos au neutre » (§ 7.1), débranche sans tourner les axes, retire les palonniers d'origine.
3. Pose le socle à plat. Descends le **servo de pan** dans le nez, axe vers le haut, côté axe vers l'avant ;
   plaque d'abord son câble contre la petite face avant, d'où il sort en bas. Descends le servo en le tenant collé
   contre le plot arrière (environ 1 mm en retrait), puis pousse-le vers l'avant jusqu'en butée : l'oreille avant
   vient se poser sur le surplomb de la paroi du nez, le câble passe dessous. Visse les deux oreilles par leurs
   trous, avec les vis du servo, **doucement** : les parois autour des avant-trous sont fines.
4. **Clipse la carte**, USB-C vers l'arrière. Le servo de tilt et le laser pendent à l'arrière, hors du socle.
5. Regroupe les fils du servo de tilt et du laser à gauche du servo de pan, glisse-les un à un par l'encoche
   de l'anneau (avant gauche) jusque dans le puits rond, puis pose la **collerette**.
6. **Tête** : pose les trois inserts M3 dans la coque basse (la grise), au fer à souder vers 220 °C, jusqu'à
   affleurer. Couche le **servo de tilt** dedans par le dessus, axe vers la droite, oreilles dans leurs rainures
   (pas de vis). Son câble sort à l'avant gauche : replie-le le long du flanc gauche et fais-le sortir par la
   fente de ce flanc.
7. Pose le cylindre du **laser** dans le demi-rond à l'avant, lentille contre le rebord. Ses deux fils partent vers
   l'arrière, passent au-dessus du servo et sortent par la même fente. Pose la coque haute terracotta droit dessus,
   vérifie qu'aucun fil n'est pincé, et serre les trois vis M3 × 8 sans forcer : le laser ne doit plus tourner ni reculer.
8. **Fourche** retournée : pousse les cinq fils un à un par la fente du dessous de la barre, la nappe du servo sur
   la tranche, en gardant 2 cm de mou vers le puits. Glisse la **languette** par le bout gauche de la barre jusqu'en
   butée : elle ferme le conduit, plus aucun fil ne peut ressortir vers le socle. Pose la fourche sur la collerette,
   **encoche du plateau rond au-dessus de celle de la collerette**. Palonnier double dans son empreinte, petite vis
   au centre. Desserre d'un quart de tour si ça frotte.
9. Couche les fils dans le canal extérieur du bras gauche. Descends la **tête entre les bras**, décalée de 5 mm
   vers la gauche, puis pousse-la vers la droite : l'axe du servo entre dans le trou du bras droit.
10. Coupe un palonnier simple à 12 mm de son centre. Tête à 45° vers le bas (**trait gravé sur son flanc gauche
    pointé vers la fente du haut du bras gauche**), enfile-le par l'extérieur du bras droit et visse la petite vis au centre :
    c'est elle qui retient la tête.
11. Pose l'**axe creux et son cache-fils** terracotta : tube vers la tête, enfilé sur les fils par sa fente,
    poussé à fond ; la bande se pince dans le canal.
12. Tourne la fourche à la main de 90° de chaque côté et incline la tête de haut en bas : rien ne doit se tendre.
    Love l'excédent dans la baie, à l'écart des deux trous de vis, et pose le couvercle.
13. Sur le meuble : bord avant du socle au ras du chant, seul le nez rond dépasse. Colle sous le socle,
    ou visse par les deux trous du fond (couvercle ôté, sans forcer).

## 7. Calibration et réglages (dans Home Assistant)

Conventions : **pan** 0° = droit devant, négatif à gauche ; **tilt** 0° = horizontal, −90° = à la verticale vers le bas.

### 7.1 Neutre mécanique (avant de visser les palonniers)

1. Servos branchés mais palonniers non montés, active **Calibration servos au neutre**.
   Les deux servos vont à 1,5 ms et y restent, laser coupé.
2. Cette position vaut **pan 0°** et **tilt −45°**. Monte la fourche et la tête sur les repères :
   encoche à l'avant du plateau rond de la fourche / encoche de la collerette,
   rainure du flanc gauche de la tête / fente du haut du bras gauche.
3. Les cannelures ont un pas d'environ 15 à 17° selon le servo : choisis le cran le plus proche, le reste se rattrape au § 7.2.
4. Désactive l'interrupteur.

### 7.2 Décalage (zéro fin)

1. Laser allumé, **Pan manuel** = 0 et **Tilt manuel** = −90.
2. Le point doit tomber au pied du meuble, dans l'axe. Corrige avec **Calibration décalage tilt**
   jusqu'à ce que le faisceau soit vertical (un fil à plomb scotché sous le nez aide).
3. Tilt manuel = −45, vise un repère au sol droit devant, corrige avec **Calibration décalage pan**.

### 7.3 Course (échelle)

Tous les servos ne font pas exactement 180° pour 0,5–2,5 ms.

1. **Pan manuel** à +90 puis −90 : le point doit longer le mur ou la face du meuble de chaque côté.
   S'il s'arrête avant, augmente **Calibration course pan** ; s'il dépasse, baisse-la.
2. **Tilt manuel** à 0 : le faisceau doit être horizontal (même hauteur sur le mur d'en face que la tourelle).
   Ajuste **Calibration course tilt**, puis revérifie −90 (§ 7.2) : les deux réglages interagissent un peu, deux passes suffisent.

Si un axe part à l'envers, passe `pan_dir` ou `tilt_dir` à `-1.0` dans le YAML. Si un servo force en butée
(bourdonnement à ±90), réduis `servo_min`/`servo_max` (par ex. 3 % et 12 %).

### 7.4 Zone de jeu

Par défaut, rectangle **Zone pan gauche/droite** × **Zone tilt bas/haut** (−60..60 et −85..−30).

Pour une zone sur mesure (polygone de 3 à 8 points) :

1. Allume le laser, amène le point sur un coin de la zone avec Pan/Tilt manuel.
2. Appuie sur **Zone de jeu ajouter la visée actuelle**. Recommence pour chaque coin, en faisant le tour dans l'ordre.
3. **Zone de jeu tracer le contour** fait deux tours du contour pour contrôle.
4. **Retirer le dernier point** / **Tout effacer** pour corriger. Avec moins de 3 points, le rectangle s'applique.

### 7.5 Zones interdites (jusqu'à 4)

1. Choisis le numéro dans **Zone interdite à régler**.
2. Vise un coin de la zone à exclure → **Zone interdite coin A** ; vise le coin opposé → **coin B**.
3. **Zone interdite effacer** la supprime. Le capteur **Zones définies** résume l'état.

Pendant un jeu, les points d'arrivée ne sont jamais tirés dans une zone interdite, et **le faisceau est coupé**
dès que la visée en traverse une (marge de 2°) ou sort de la zone de jeu. En pilotage manuel rien n'est masqué,
sinon on ne pourrait pas apprendre les zones.

Les zones sont des angles : si tu déplaces la tourelle, il faut les refaire.

## 8. Utilisation

| Entité | Rôle |
|---|---|
| Interrupteur **Jeu** | Lance/arrête une session (laser allumé, retour au repos tête en bas à la fin) |
| Sélecteur **Mouvement** | Mix, Aléatoire, Proie (petits bonds, pauses, fuites), Balayage, Cercle, Huit, Zigzag |
| **Intensité** (10–100 %) | Vitesse et nervosité |
| **Durée de jeu** (1–30 min) | Arrêt automatique |
| Lumière **Laser** | Marche/arrêt et luminosité (PWM) |
| **Pan manuel**, **Tilt manuel** | Visée à la main (arrête le jeu en cours) |
| Bouton **Repos** | Arrêt, laser éteint, tête en bas |
| **Extinction auto du laser** | Coupe un laser oublié allumé en manuel (3 min par défaut, 0 = jamais) |
| **Temps de jeu restant** | Capteur, en secondes |

Actions pour scripts et automatisations :

```yaml
action: esphome.tourelle_laser_demarrer_jeu
data:
  mouvement: "Proie"
  intensite: 60
  duree_min: 5
```

Aussi `esphome.tourelle_laser_arreter_jeu` et `esphome.tourelle_laser_viser` (`pan`, `tilt`).

## 9. Sécurité

- **Laser** : le module retenu est un classe 3R à pleine puissance. Un faisceau direct dans l'œil
  (chat ou humain) peut blesser. Rien dans la forme de la tourelle ne limite la visée : ce sont les
  réglages qui sont censés le faire. Garde **Zone tilt haut** sous l'horizontale, exclue les zones où
  des yeux peuvent se trouver (canapé, lit, surfaces réfléchissantes : miroir, vitre, écran, carrelage brillant),
  et ne regarde jamais dans le faisceau. La luminosité se baisse depuis la lumière « Laser ».
- **Chute** : la tourelle tient debout sans lest (marge estimée d'environ 3, non vérifiée en vrai), mais une
  pression d'environ 25 g sur la tête suffit à la faire basculer. Il faut donc la coller ou la visser sur le meuble. Un chat qui grimpe sur le meuble peut quand même la pousser.
- **Chat** : finis les sessions sur quelque chose d'attrapable (jouet, friandise), un point insaisissable frustre.
  Une automatisation peut déclencher le distributeur de friandises quand l'interrupteur « Jeu » repasse à off.

## 10. Idées d'amélioration

- Automatisations : session à heure fixe, seulement si quelqu'un est présent, pas la nuit.
- Fin de session automatique sur un point « récompense » appris, couplé au distributeur de friandises.
- Variante pincée ou vissée sur le plateau du meuble si l'adhésif ne suffit pas.
