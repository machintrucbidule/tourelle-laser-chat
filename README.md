# Tourelle laser pour chat

Tourelle pan/tilt posée en haut d'un meuble (~2 m) pour faire jouer un chat avec un point laser.
ESP32-C6 Super Mini, deux micro-servos, un module laser, sept pièces imprimées.

Deux firmwares au choix, pour le même matériel :

| | Dossier | Pour qui |
|---|---|---|
| **Autonome** | [firmware/autonome](firmware/autonome) | Sans domotique : interface web embarquée, programmes horaires, mises à jour automatiques depuis ce dépôt |
| **ESPHome** | [firmware/esphome](firmware/esphome) | Intégration à Home Assistant |

Contenu du dépôt :

- [impression/](impression/) : les sept pièces à imprimer, un STL par pièce, déjà orientées pour le plateau
- [firmware/autonome](firmware/autonome) : firmware autonome (Arduino + PlatformIO)
- [firmware/esphome](firmware/esphome) : configuration ESPHome
- [.github/workflows](.github/workflows) : compilation et publication des versions du firmware autonome

> Rien de tout ceci n'a encore été imprimé ni monté : les ajustements listés plus bas sont à
> essayer sur la première impression. Fais vérifier le montage par quelqu'un de compétent avant
> de l'utiliser, en particulier la tenue sur le meuble et l'usage du laser.

## 1. Principe

Pan-tilt classique, **entièrement au-dessus du meuble** : rien ne descend devant la dernière étagère.
Sept pièces imprimées : cinq pour la tourelle, plus deux coques qui se clipsent sur les bras de la fourche.

- **Socle** de 51,7 × 52 mm, haut de 31 mm, posé au ras du bord avant du meuble. Le servo de pan y est debout dans
  un **caisson** ajusté autour de son boîtier, qui encaisse le couple de rotation. La carte est juste derrière.
- Un **nez rond** dépasse du bord de 19,5 mm, au niveau du socle. C'est lui qui permet au faisceau d'atteindre le
  sol sur les côtés.
- Une **fourche** pivote sur le socle (pan, ±90°). Une **tête** en deux coques s'incline entre ses bras (tilt, de
  −90° = à la verticale vers le bas, jusqu'à +30° vers le haut).
- Le **laser est centré** dans la tête : comportement identique à gauche et à droite.
- **Fils** : ils sortent de la tête par le pivot gauche, descendent dans une rainure ouverte sur le flanc du bras
  gauche, passent dans une rainure ouverte sur le dessus de la barre de la fourche, où ils reposent par leur poids,
  et tombent dans un puits à côté du caisson. Rien ne pend sous la barre. Ils se voient de dessus, de l'arrière et
  sur le flanc gauche.
- Dessous du socle plat (à coller), plus **deux trous ø4,4** dans le fond pour le visser.

- **Lest** : six écrous M8 standard (4,4 g pièce, 26 g en tout), trois empilés dans chaque coin arrière du socle,
  retenus par le couvercle.

> **Stabilité** : avec ses six écrous, la tourelle tient posée sans fixation, avec une marge estimée à environ 2,5
> contre le basculement (2,3 avec un MG90S en tilt). C'est un calcul à la main, pas un essai. Une poussée de 25 à
> 35 g sur l'avant de la tête suffit encore à la faire basculer : un coup de patte peut la faire tomber. Colle-la
> ou visse-la en seconde sécurité. **Sans les écrous, elle bascule toute seule.**

Faisceau : il passe à la verticale (−90°) à tous les angles de pan, vérifié par tracé de rayon sur le modèle.
Tête tournée à ±90°, le bord du faisceau passe à **3,5 mm devant la face du meuble** : un plateau ou une porte
qui déborde de plus que ça le coupera dans cette position.

## 2. BOM

| Qté | Composant | Remarque |
|---|---|---|
| 1 | ESP32-C6 Super Mini | Logement prévu pour une carte de 18,2 × 26 mm (25,5 à 26,5), USB-C centré. **Mesure la tienne** : il en existe de 22,5 à 26 mm de long |
| 2 | Micro servo 9 g, SG90 ou MG90S | Il en faut **deux** (pan + tilt), avec leurs vis et **un palonnier à un bras chacun** |
| 1 | Module laser rouge 650 nm, tête cuivre ø6 × 10,5 mm, 5 V | Celui de l'annonce. Classe 3R (~5 mW), voir § 9 |
| 3 | Inserts laiton M3 à poser à chaud, ~4,6 mm de diamètre extérieur, 4 à 5,7 mm de long | Fermeture de la tête (alésages ø4,1, paramètre 4,0 à 4,6) |
| 3 | Vis M3 × 8 à tête cylindrique six pans creux | Fermeture de la tête, clé de 2,5 mm |
| 6 | Écrous hexagonaux M8 standard (13 mm sur plats, 6,5 mm d'épaisseur, ~4,4 g) | Lest, 3 par coin arrière. **Indispensables** |
| – | Adhésif double face au choix, **ou** 2 vis à bois à tête ronde ø3,5–4 mm | Seconde sécurité sous le socle, conseillée |
| – | Fil souple 28–30 AWG (~40 cm), gaine thermo 1,5–2 mm | Rallonge des deux fils du laser à 19 cm |
| 1 | Chargeur USB 5 V 2 A + câble USB-C | Un port USB de box/TV est trop faible pour les servos |
| ~48 g | PLA anthracite, dont la coque haute de la tête en terracotta | |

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
| ESP32-C6 Super Mini | 18,2 mm de large au bord nu, 18,5 mm au niveau des soudures, 26 mm de long ; paramètres `board_w`, `board_l`, `relief_l` du socle |
| Laser | cylindre laiton ø6 × 10,5 mm + petit circuit à l'arrière, 13,2 mm en tout ; la tête accepte 12,5 à 14,5 mm |

## 3. Câblage

Tout se soude **sur l'établi, avant montage** : le faisceau complet se pose ensuite d'un bloc dans les pièces.

```
USB-C ── ESP32-C6 Super Mini
           5V  ──┬── fil rouge servo pan
                 ├── fil rouge servo tilt
                 └── fil rouge du laser
           GND ──┬── fil marron servo pan
                 └── fil marron servo tilt
           GPIO18 ── fil orange servo pan
           GPIO19 ── fil orange servo tilt
           GPIO20 ── fil bleu du laser
```

- **Pastilles utilisées** : les six premières du bord droit en partant du port USB (carte vue de dessus, USB en
  haut) : 5V, GND, 3V3 (libre), GPIO20, GPIO19, GPIO18. Le socle est dégagé sur toute cette portion.
- **Zones à garder sans soudure** : les clips s'appuient entre 20 et 25 mm du bout USB, sur les deux grands côtés
  (pastilles GPIO14 et GPIO9 à droite, GPIO6 et GPIO7 à gauche), et un petit bloc retient le coin arrière gauche,
  au-dessus de la pastille TX.
- **Longueurs de fil nécessaires**, de la pastille jusqu'au composant, mou de rotation compris (estimées le long
  des trajets modélisés, pas mesurées sur un montage) :

  | Fil | Par le fond du socle | Par-dessus la paroi du caisson |
  |---|---|---|
  | Servo de pan | 8,5 cm | – |
  | Servo de tilt | 21 cm | 17,5 cm |
  | Laser (les deux fils) | 22 cm | 18,5 cm |

  Les câbles de servo peuvent rester à leur longueur d'origine (environ 25 cm) : l'excédent replié occupe 4 à 5 cm³
  et il y a environ 9 cm³ libres au-dessus de la carte, plus 10 cm³ de chaque côté du caisson. Garde-le hors du nez
  rond, où le mou des fils doit bouger librement. Les fils d'origine du laser sont trop courts : à rallonger.
- Soude les fils par le dessus de la carte, ils repartent vers l'avant.
- Le laser est alimenté en 5 V et c'est la broche GPIO20 qui ferme son circuit côté masse : le firmware l'allume
  en mettant la broche à 0 (sortie inversée, firmware 1.5.0 ou plus récent). **Mets le firmware à jour avant de
  brancher le laser ainsi** : avec un firmware plus ancien, il resterait allumé en permanence.
  Éteinte, la broche est laissée en l'air (drain ouvert) : aucun courant ne passe dans le laser.
- Mesure le courant du laser sous 5 V avant de le câbler : jusqu'à ~30 mA, c'est bon en direct (23 mA mesurés
  sur le module de l'annonce).
  Au-delà, intercale un transistor (un IRLZ44N convient : grille sur GPIO20 avec 10 kΩ vers GND,
  source au GND, drain au fil bleu, fil rouge au 5V) et retire l'inversion de la sortie.
- Les broches sont modifiables en tête du YAML (`pin_pan`, `pin_tilt`, `pin_laser`).
  Vérifie la sérigraphie de ta carte : l'ordre des pastilles varie d'un fabricant à l'autre.

## 4. Impression

Sept pièces, un fichier STL chacune dans `impression/`, déjà posées sur leur face d'impression : glisse les sept
dans le slicer et laisse-le les disposer. PLA, buse 0,4, couches 0,2, environ 57 g.

**Supports** : les pièces sont dessinées pour s'en passer, mais ce n'est pas vérifié par un tranchage. L'outil de
conception avait d'ailleurs activé les supports sur le socle, la fourche et les deux coques de la tête. Regarde
l'aperçu des surplombs après tranchage et active les supports (automatiques, en arbre) là où il en signale.

| Pièce | Rôle |
|---|---|
| Socle | Caisson du servo de pan, carte, puits des fils, logements du lest, rebords du couvercle |
| Couvercle coulissant | Ferme tout le dessus du socle ; se glisse par l'arrière |
| Fourche | Barre, deux bras, rainures ouvertes pour les fils, cône du pivot gauche, empreintes des palonniers |
| Tête, coque basse | Servo de tilt, laser, gorge du pivot |
| Tête, coque haute | Ferme la tête et pince le laser (3 vis M3 dans des inserts) |
| Coque du bras gauche | Cache la rainure des fils, le pivot et la fente du haut du bras. Clipsée, 9,4 × 33 × 37,3 mm |
| Coque du bras droit | Cache le palonnier de tilt et sa vis. Clipsée, se retire à la main, 8,4 × 33 × 37,3 mm |

Encombrement du socle, 51,7 × 52 × 31 mm :

- **Largeur 51,7** : la carte (18,2 + jeu), le dégagement des soudures, deux cloisons et les deux logements d'écrous.
- **Profondeur 52** : caisson jusqu'à 17 mm derrière le bord, 5,5 pour la butée de la carte et les fils, carte 26,
  le reste pour la paroi arrière.
- **Hauteur 31** : fond 1,2, caisson 18,8 (un MG90S fait 18,5 sous ses oreilles), oreilles 2,5, haut du servo 8,3,
  0,3 sous la fourche.

Passages de fils, pour cinq fils de 1,5 mm au plus (8,8 mm² de fil). La nappe du servo passe entière, sur la tranche :

| Passage | Section | Ouvert vers |
|---|---|---|
| Encoche d'entrée, avant gauche du plateau rond | 3,2 mm de large | le bord avant |
| Descente dans le puits | 4,8 × 4,9 mm | l'encoche |
| Rainure du dessus de la barre | 6,0 × 4,4 mm | le haut |
| Rainure du bras gauche | 5,0 × 4,9 mm, une ailette à mi-hauteur | le côté |
| Trou et fente du pivot | ø6, fente de 3,6 mm | le haut |

Palonniers : les deux axes prennent un **palonnier à un bras, entier**. Cotes mesurées : moyeu ø7,08, bras de 5,95 mm
près du moyeu à 4,9 mm au bout, 19,6 mm de long en tout, bras épais de 1,65 mm, moyeu haut de 3,91 mm. Le filetage
de l'axe du servo commence environ 1,6 mm sous le dessus du palonnier.

- **Tilt** : empreinte dans le flanc du bras droit, nervures qui pincent le bras, vis courte (5 mm) directement sur
  le palonnier. Dimensionnée pour un **MG90S** : boîtier dépassant de 1,4 mm du flanc de la tête, axe à 5,69 mm.
  Pour un SG90, paramètres `tilt_boss_proud` 2,4 et `tilt_shaft_proud` 6,8.
- **Pan** : empreinte sous la barre. Le palonnier s'y pousse droit par le dessous. Près du bout, le bras est pincé
  entre un appui fixe (flanc avant) et une paroi à ressort (flanc arrière, 1,2 mm d'épaisseur, dessinée 0,55 mm dans
  la place du bras, paramètre `pan_pinch`). Les deux sont des parois verticales à l'impression, donc à la bonne cote.
  La hauteur est donnée à un seul endroit : un cône autour de la vis, où s'assoit le moyeu. Aucune surface pontée ne
  touche le palonnier, pour que la fourche reste d'aplomb. Une **vis longue de 8 mm sous tête** traverse la barre et serre le tout
  sur l'axe ; sa tête appuie sur 1,0 mm de plastique. Prise estimée dans l'axe : environ 3,5 mm.
  La fourche reste à environ 0,9 mm du socle (palonnier supposé à 5,2 mm au-dessus du bord du socle, vis serrée).

Un palonnier à deux bras ne tient pas sur l'axe de pan : son second bras buterait dans le pied du bras gauche.

Ajustements **non vérifiés**, à essayer sur la première impression :

- **mou des fils dans le puits** pendant le pan de ±90° : calculé, pas simulé. C'est le premier point à essayer ;
- **coques des bras** : elles tiennent par deux bourrelets de 0,3 mm qui s'engagent dans de petites encoches des
  bords avant et arrière de chaque bras (paramètre `bead`). Elles peuvent être dures à poser, lâches, ou se fendre ;
  la coque gauche laisse 2 mm pour les fils au niveau du pivot, des fils raides peuvent la repousser ;
- **pincement du palonnier de pan** : non essayé. Force estimée par simulation, incertaine de moitié, et le PLA
  fléchi en perd environ la moitié avec le temps. Dans un sens de rotation le bras appuie sur l'appui fixe ; dans
  l'autre il n'est retenu que par le ressort et le serrage de la vis : un jeu peut réapparaître dans ce sens lors
  des mouvements brusques. Trop lâche ou trop dur : régler `pan_pinch` (0,15 à 0,6) ;
- **hauteur du palonnier de pan** : 5,2 mm au-dessus du bord du socle, déduite de jeux mesurés de 2,5 et 1,0 mm ;
  si le palonnier se place plus haut ou plus bas, le jeu au-dessus du socle varie d'autant ;
- plafond de l'empreinte de pan : un pont de 12,9 mm qui passe 0,9 mm au-dessus du palonnier ; une impression
  médiocre pourrait le faire descendre jusqu'à lui ;
- rainure de la barre : deux languettes laissent 3,4 mm d'ouverture ; à voir si elles suffisent pour une nappe raide ;
- la tête de la vis de pan appuie sur un rebord de 1,0 mm : il casse si on serre trop ;
- cotes du MG90S tirées de deux mesures et d'une valeur publiée ;
- servo de pan tenu vers le bas par une seule vis (oreille arrière) : tirer la tête vers le haut soulève son avant,
  et le jeu du caisson (0,2 mm par côté, réglable) peut le laisser vibrer ;
- cône du pivot gauche et sa gorge (0,2 mm de jeu) ;
- couvercle coulissant (0,2 mm de jeu), sans cran de retenue ;
- pincement du laser entre les deux coques : alésage ø6,0, réglable de 5,9 à 6,4 ;
- taille réelle des inserts, et tenue des trois bossages à la chaleur (parois de 1,3 à 1,5 mm au plus fin) ;
- MG90S : ajusté d'après ses cotes publiées, pas modélisé à part ;
- clips de la carte à l'avant et bloc de retenue au coin arrière gauche : prévus pour une carte de 1,0 à 1,6 mm
  d'épaisseur ; le bloc limite le soulèvement sans appuyer. Débord du connecteur USB-C supposé de 1,3 mm ;
- position des pastilles prise sur le schéma de brochage, pas mesurée sur la carte ;
- lest : chaque pile d'écrous est plaquée par une lame-ressort imprimée dans le socle (0,6 mm d'épaisseur),
  prévue pour des écrous de 12,7 à 13,2 mm sur plats. Sa force est estimée, pas mesurée ; le PLA se détend sous
  charge constante, donc le serrage baissera avec le temps, et un écrou soulevé par un choc pourrait cliqueter
  sous le couvercle ;
- cette lame s'imprime depuis le plateau entre deux jeux de 0,8 et 1,6 mm : une première couche trop écrasée peut
  la souder au fond. Deux fentes d'environ 2,5 × 9 mm restent visibles sous le socle ;
- rebords du couvercle amincis à 0,8 mm (retenue de 0,6 mm par côté), cloison de 0,65 mm entre écrous et carte.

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
3. Reviens sur ton réseau et ouvre **http://laser.local** (ou le nom choisi).
4. Un **parcours de configuration** s'ouvre et te guide : montage, hauteur, « Ma pièce » (voir Zones),
   zones interdites, programmes. Il se relance depuis Réglages.

**Ce que fait l'interface**

- **Jeu** : une vue de dessus en mètres de la zone autorisée, avec en pointillé la surface où le jeu aura lieu. On choisit où
  jouer, la taille de la surface, le style, l'intensité et la durée (10 s à 15 min, 2 min par défaut). Dès qu'on change
  l'endroit ou la taille, le laser fait vite le tour de la surface pendant 1,5 s pour la montrer au sol.
  En dessous, la visée manuelle : toucher la carte pour viser, curseurs limités à la zone autorisée, laser, repos.
- **Zones** : « Ma pièce » règle tout d'un coup. On amène le point laser au pied du meuble, puis dans chaque angle de la pièce
  (d'abord au pied du mur pile à gauche puis pile à droite de la tourelle, sur la même ligne que le pied du meuble : ce
  demi-tour exact donne la course réelle du servo ; puis les angles en faisant le tour, 3 à 8 points en tout), et on valide chacun.
  La pièce se dessine vue de dessus au fur et à mesure. Chaque point se reprend ensuite : on le touche sur le dessin, le laser y va,
  et on peut le déplacer, le supprimer ou insérer un angle après lui. Le pied du meuble donne la verticale, les angles forment la zone
  autorisée : il n'y a aucun chiffre à régler et seule la hauteur de la tourelle est demandée. On vise avec une croix :
  par direction, un petit pas (0,5°) et un grand (5°). Les tailles en mètres restent approximatives en profondeur (course
  du servo d'inclinaison supposée normale). Puis 4 endroits de jeu à nommer et placer,   4 zones interdites. Les endroits apparaissent sur les cartes.
- **Au branchement**, laser éteint : la tête se met au repos, pointe droit devant, puis fait un gauche-droite quand elle est
  connectée au Wi-Fi de la maison (pas de gauche-droite sur son réseau de configuration), et revient au repos.
- **Programmes** : jusqu'à 12, chacun avec heure, jours, style (ou « au hasard »), durée, endroit (ou « au hasard »),
  surface, intensité et départ décalé au hasard. Un programme ne coupe jamais un jeu ou une calibration en cours.
- **Réglages** : hauteur de la tourelle, puissance et extinction du laser, mise à jour, réseau, calibration des servos (repliée : la mise au neutre pour monter les palonniers). Le laser s'éteint et la tête revient au repos toute seule après quelques minutes sans rien toucher ; tant qu'on vise, les servos tiennent leur position, et maintenance : relancer le guide, redémarrer, **réinitialisation
  d'usine** (efface tout, Wi-Fi compris ; la tourelle repart sur son propre réseau « Tourelle-Laser »).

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
   Copie aussi `firmware/esphome/proie.h` dans le dossier de configuration d'ESPHome, à côté du YAML :
   c'est le moteur de mouvement, partagé avec le firmware autonome.
2. Ajoute dans les secrets ESPHome `tourelle_laser_api_key` (voir `firmware/esphome/secrets.yaml.example`) ;
   `wifi_ssid` et `wifi_password` s'ils n'existent pas déjà.
3. Premier flash par USB (maintenir BOOT en branchant si la carte n'est pas détectée), puis OTA.
4. Home Assistant découvre l'appareil « Tourelle laser ».

Les sections 7 et 8 décrivent les réglages tels qu'ils apparaissent dans Home Assistant ; l'interface du firmware
autonome propose les mêmes, sous les mêmes noms.

## 6. Montage

Les fils se soudent sur l'établi, puis tout le faisceau se pose d'un bloc : aucune soudure dans les pièces,
aucun fil à enfiler, tout se pousse dans des fentes ouvertes.

1. **Prépare les fils** (§ 3 : longueurs, pastilles, zones sans soudure) et flashe l'ESP32 par USB.
2. **Soude tout sur la table** (§ 3), fils par le dessus de la carte.
3. **Essaie et mets au neutre** : servos et laser doivent répondre. Active « Calibration servos au neutre » (§ 7.1),
   débranche sans tourner les axes, retire les palonniers d'origine en gardant leurs petites vis.
4. **Servo de pan** : axe vers le haut, côté axe vers l'avant, il descend tout droit dans son caisson ; son câble
   descend par la fente de la paroi avant, sans rien plier. Visse l'oreille arrière avec une vis du servo, sans
   forcer. L'oreille avant n'a pas de vis : c'est le caisson qui tient le servo. Mène le câble par la droite du
   caisson jusqu'à la carte.
5. **Pose la carte** juste derrière le caisson, USB-C vers l'arrière : engage d'abord l'arrière, incliné, sous le
   petit bloc du coin arrière gauche, puis appuie sur l'avant jusqu'au clic des deux clips. Les fils du servo de tilt et du laser
   partent par la gauche du caisson, vers le nez rond.
6. **Inserts** : pose les trois inserts M3 dans la coque basse de la tête (la grise), au fer vers 220 °C, jusqu'à
   affleurer.
7. **Servo de tilt** : pose-le par le dessus dans la coque basse, axe vers la droite, oreilles dans leurs rainures
   (pas de vis). Replie son câble le long du flanc gauche et fais-le sortir par la fente de ce flanc.
8. **Laser** : cylindre dans le demi-rond à l'avant, lentille contre le rebord. Ses fils partent vers l'arrière,
   passent au-dessus du servo et sortent par la même fente.
9. **Ferme la tête** : coque haute posée droit dessus, aucun fil pincé, trois vis M3 × 8 serrées sans forcer.
   Le laser ne doit plus tourner ni reculer.
10. **Fils sur la fourche** : tiens la fourche au-dessus du socle. Passe les fils par l'encoche à l'avant gauche du
    plateau rond, jusqu'au trou carré : la nappe du servo entre entière, sur la tranche, puis les deux fils du
    laser. Couche-les dans la rainure du dessus de la barre, vers la gauche puis vers l'arrière le long du bras
    gauche : la nappe descend sur la tranche par l'ouverture de 3,4 mm à côté du bras, puis se couche à plat sous
    les deux languettes. Garde 2 cm de mou sous le trou carré, vers le socle.
11. **Palonnier de pan, puis la fourche** : fourche retournée, pousse un palonnier à un bras droit dans l'empreinte du
    dessous, bras vers le bras droit de la fourche, côté plat (celui de la vis) vers le fond, jusqu'au fond : le
    bout du bras force un peu entre l'appui et la paroi à ressort. Il ne doit ni tomber ni bouger. Pose la fourche sur l'axe du servo de pan (servo au neutre, fourche droit
    devant, repère avant au-dessus de celui du nez). Visse par le trou du dessus une **vis longue (8 mm sous tête)** :
    elle perce une fine peau de plastique, traverse le palonnier et prend dans l'axe. Serre jusqu'au blocage, **sans
    forcer**. La fourche doit rester à environ 1 mm du socle, d'aplomb, sans le toucher en tournant.
    À faire **avant** de monter la tête.
12. **Tête dans la fourche** : derrière le bras gauche, remonte les fils dans la rainure ouverte de son flanc
    extérieur jusqu'au trou du pivot, la nappe sur la tranche derrière l'ailette. Tiens la tête penchée à 45° vers
    le bas et descends-la tout droit : à gauche sa gorge coiffe le cône du bras, à droite l'axe du servo descend
    dans la fente, et les fils descendent dans la fente du haut du bras gauche.
13. **Palonnier de tilt** : un palonnier à un bras, entier. Tête à 45° vers le bas (trait gravé sur son flanc gauche
    pointé vers le haut du bras gauche), enfile-le par l'extérieur du bras droit, moyeu poussé à fond sur l'axe,
    bras vers le bas dans l'empreinte. Visse la petite vis au centre : le bout du bras ne doit pas se soulever.
14. **Coques des bras** : pousse chaque coque sur son bras par l'extérieur jusqu'au clic des deux bourrelets. La
    gauche, plus épaisse, passe par-dessus les fils sans les pincer. Elles se retirent en glissant un ongle sous
    leur bord inférieur.
15. **Vérifie, leste et ferme** : tourne la fourche de 90° de chaque côté et incline la tête de haut en bas, rien
    ne doit se tendre ni frotter. Pose trois écrous M8 dans chaque coin arrière : à plat, un par un, un plat tourné vers
    la carte, poussés jusqu'au fond contre la lame-ressort. Glisse ensuite le couvercle par l'arrière jusqu'en
    butée. Les écrous se mettent **avant** de coller le socle.
16. **Sur le meuble** : bord avant du socle au ras du chant, seul le nez rond dépasse. Colle sous le socle, ou visse
    par les deux trous du fond (à 27,5 mm du bord du meuble), couvercle tiré vers l'arrière.

## 7. Calibration et réglages (dans Home Assistant)

Conventions : **pan** 0° = droit devant, négatif à gauche ; **tilt** 0° = horizontal, −90° = à la verticale vers le bas.

### 7.1 Neutre mécanique (avant de visser les palonniers)

1. Servos branchés mais palonniers non montés, active **Calibration servos au neutre**.
   Les deux servos vont à 1,5 ms et y restent, laser coupé.
2. **Débranche l'USB sans désactiver l'interrupteur.** Un servo hors tension garde sa position tant qu'on ne tourne
   pas son axe à la main. Si tu désactives avant de débrancher, la tête repart en position de repos (vers le bas)
   et il faut recommencer.
3. Hors tension, cette position vaut **pan 0°** et **tilt −45°**. Monte la fourche et la tête sur les repères :
   fente à l'avant de la fourche / encoche du nez du socle,
   trait gravé sur le flanc gauche de la tête / haut du bras gauche. Visse les palonniers.
4. Les cannelures ont un pas d'environ 15 à 17° selon le servo : choisis le cran le plus proche, le reste se rattrape au § 7.2.
5. Rebranche. Au redémarrage le mode calibration est coupé et la tête va au repos.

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

### 7.4 Zone autorisée, surface de jeu

Deux notions distinctes :

- La **zone autorisée** se règle une fois : c'est tout ce que le laser a le droit d'éclairer.
- La **surface de jeu** se choisit à chaque lancement : un disque au sol, plus petit, dans lequel la proie vit.

**Zone autorisée.** Par défaut, rectangle **Zone pan gauche/droite** × **Zone tilt bas/haut** (−60..60 et −85..−30).
Pour une zone sur mesure, on vise les coins de la pièce, au sol (3 à 8 coins). Entre deux coins, le bord est une
droite au sol, comme un mur : une pièce rectangulaire se règle en 4 coins. Règle d'abord **Hauteur de la tourelle**,
dont la forme dépend.

1. Allume le laser, amène le point sur un coin de la zone avec Pan/Tilt manuel.
2. Appuie sur **Zone autorisée ajouter la visée actuelle**. Recommence pour chaque coin, en faisant le tour dans l'ordre.
3. **Zone autorisée tracer le contour** fait deux tours du contour pour contrôle.
4. **Retirer le dernier point** / **Tout effacer** pour corriger. Avec moins de 3 points, le rectangle s'applique.

**Surface de jeu.** Règle d'abord **Hauteur de la tourelle** (2 m par défaut) : elle sert à convertir les distances
au sol en angles. Puis, à chaque jeu :

- **Surface de jeu** : diamètre du disque au sol, de 0,5 à 4 m. C'est une approximation, pour un sol plat.
- **Où jouer** : le centre du disque. Centre de la zone, un des 4 **emplacements** enregistrés (viser l'endroit,
  choisir le numéro dans **Emplacement à régler**, puis **Emplacement = visée actuelle**), la visée actuelle, ou
  **au hasard dans la zone**, tiré à chaque lancement.

Dès qu'on change l'un des deux, le laser fait vite le tour du disque pendant 1,5 s pour le montrer au sol
(sauf pendant un jeu, et sauf avec « au hasard »).

### 7.5 Zones interdites (jusqu'à 4)

1. Choisis le numéro dans **Zone interdite à régler**.
2. Vise un coin de la zone à exclure → **Zone interdite coin A** ; vise le coin opposé → **coin B**.
3. **Zone interdite effacer** la supprime. Le capteur **Zones définies** résume l'état.

Pendant un jeu, les points d'arrivée ne sont jamais tirés dans une zone interdite, et **le faisceau est coupé**
dès que la visée en traverse une (marge de 2°) ou sort de la zone autorisée. En pilotage manuel rien n'est masqué,
sinon on ne pourrait pas apprendre les zones.

Les zones sont des angles : si tu déplaces la tourelle, il faut les refaire.

## 8. Utilisation

| Entité | Rôle |
|---|---|
| Interrupteur **Jeu** | Lance/arrête une session (laser allumé, retour au repos tête en bas à la fin) |
| Sélecteur **Style de jeu** | Proie (un peu de tout), Calme (lent, pour chaton ou vieux chat), Nerveux (sprints et feintes), Cache-cache (disparaît souvent) |
| **Surface de jeu** (0,5–4 m) | Diamètre au sol du disque où la proie évolue |
| Sélecteur **Où jouer** | Centre de la surface : centre de la zone, au hasard, emplacement 1 à 4, visée actuelle |
| **Intensité** (10–100 %) | Vitesse de pointe et durée des pauses |
| **Durée de jeu** (10 s–15 min) | Arrêt automatique ; 2 min par défaut |
| Lumière **Laser** | Marche/arrêt et luminosité (PWM) |
| **Pan manuel**, **Tilt manuel** | Visée à la main (arrête le jeu en cours) |
| Bouton **Repos** | Arrêt, laser éteint, tête en bas |
| **Extinction auto du laser** | Coupe un laser oublié allumé en manuel (3 min par défaut, 0 = jamais) |
| **Temps de jeu restant** | Capteur, en secondes |

**Comment le point se comporte.** Il joue une proie, au sol, à des vitesses réelles : le plus souvent à l'affût
(immobile, avec de rares tressaillements), il rampe, part en sprint court, trottine nerveusement, tourne en rond,
frétille sur place, feinte (part, s'arrête net, repart ailleurs), fuit à l'autre bout de la surface, **se cache**
(laser éteint, il ressort ailleurs) ou **guette** (il petits déplacements sur place, sans s'éteindre). Après une course il se fige souvent.
À 50 % d'intensité, en simulation sur 10 minutes et une surface de 1,2 m : environ 0,25 m/s en moyenne, 1,6 m/s en
pointe, immobile un peu plus de la moitié du temps, visible près de 90 % du temps (70 % en « Cache-cache »).
Ces chiffres viennent d'une simulation, pas d'un essai avec un chat.

Actions pour scripts et automatisations :

```yaml
action: esphome.tourelle_laser_demarrer_jeu
data:
  style: "Proie"
  intensite: 60
  duree_s: 120
  surface_m: 1.5
  ou: "Au hasard dans la zone"
```

Aussi `esphome.tourelle_laser_arreter_jeu` et `esphome.tourelle_laser_viser` (`pan`, `tilt`).

## 9. Sécurité

- **Laser** : le module retenu est un classe 3R à pleine puissance. Un faisceau direct dans l'œil
  (chat ou humain) peut blesser. Rien dans la forme de la tourelle ne limite la visée : ce sont les
  réglages qui sont censés le faire. Garde **Zone tilt haut** sous l'horizontale, exclue les zones où
  des yeux peuvent se trouver (canapé, lit, surfaces réfléchissantes : miroir, vitre, écran, carrelage brillant),
  et ne regarde jamais dans le faisceau. La luminosité se baisse depuis la lumière « Laser ».
- **Chute** : la tourelle tient posée grâce à ses six écrous de lest, avec une marge estimée et non essayée.
  Une poussée légère sur la tête suffit à la faire basculer : colle-la ou visse-la. Un chat qui grimpe sur le
  meuble peut quand même la pousser ou l'arracher.
- **Chat** : finis les sessions sur quelque chose d'attrapable (jouet, friandise), un point insaisissable frustre.
  Une automatisation peut déclencher le distributeur de friandises quand l'interrupteur « Jeu » repasse à off.

## 10. Idées d'amélioration

- Automatisations : session à heure fixe, seulement si quelqu'un est présent, pas la nuit.
- Fin de session automatique sur un point « récompense » appris, couplé au distributeur de friandises.
- Variante pincée ou vissée sur le plateau du meuble si l'adhésif ne suffit pas.
