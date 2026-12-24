// Tourelle : servos pan/tilt, laser, zones, et le moteur de proie pendant un jeu
#pragma once
#include <Arduino.h>

#include "proie.h"

class Turret {
 public:
  void begin();
  void tick();  // à appeler en boucle ; travaille à 50 Hz

  // style : 0..3, ou -1 pour "au hasard" ; surface : diamètre au sol en mètres (0 = réglage général)
  // where : centre du jeu (WHERE_RANDOM, WHERE_ZONE, 1..4 emplacement enregistré, WHERE_AIM visée actuelle)
  // durationS : durée en secondes (10 à 900)
  void startPlay(int style, int intensity, int durationS, float surface = 0, int where = 0);
  void stop();  // arrêt, laser éteint, retour au repos
  void aim(float pan, float tilt);
  void setLaser(bool on);
  void setCalib(bool on);
  // Animation de démarrage, laser éteint : repos, puis la tête pointe en face et attend le Wi-Fi.
  // wifiResult(true) : 45° à gauche, 45° à droite, puis repos. wifiResult(false) : repos directement.
  // Le résultat peut arriver avant la fin du premier mouvement : il est gardé et joué à son tour.
  // Tout autre ordre (viser, jouer, arrêter...) interrompt l'animation.
  void bootAnim();
  void wifiResult(bool connected);
  bool animating() const { return anim_ != 0; }
  // Calibration par repères : on pilote les servos directement, en niveaux (-1..1), sans passer par les
  // angles. Tout autre ordre (viser, jouer, arrêter) en sort.
  void setRaw(float levelPan, float levelTilt);
  bool raw() const { return raw_; }
  // Niveaux actuels des servos
  float levelPan() const;
  float levelTilt() const;
  void traceZone();
  // Montre la surface de jeu : le laser fait vite le tour du disque pendant 1,5 s, puis tout revient
  // comme avant. Faux (et rien ne se passe) pendant un jeu, ou si l'endroit est « au hasard ».
  bool showSurface(int where, float surface);

  bool playing() const { return play_; }
  bool tracing() const { return trace_; }
  bool calib() const { return calib_; }
  bool laser() const { return laserOn_; }
  bool busy() const { return play_ || trace_ || calib_ || raw_ || anim_; }
  // Visée actuelle (pendant un tour de surface : celle où la tête reviendra)
  float pan() const { return ring_ ? manPan_ : curPan_; }
  float tilt() const { return ring_ ? manTilt_ : curTilt_; }
  int pattern() const { return playPattern_; }
  uint32_t remainingS() const;

  // Centre de la surface de jeu, en angles, pour le choix donné. Faux si le choix est « au hasard »
  // et qu'aucun jeu n'est en cours (il n'y a alors pas encore de centre).
  bool playCenter(int where, float &pan, float &tilt) const;
  // Vrai si le laser a le droit d'éclairer ce point pendant un jeu
  bool allowed(float p, float t) const;
  // Limites de la visée manuelle : la course des servos, et en gauche/droite les angles de la pièce
  void aimLimits(float &p0, float &p1, float &t0, float &t1) const;

 private:
  void zoneBounds(float &pmin, float &pmax, float &tmin, float &tmax) const;
  void writeServos();
  void endRaw();
  void writeLaser();
  static bool permis(float x, float y, void *ctx);

  uint32_t lastTick_ = 0;
  float curPan_ = 0.0f, curTilt_ = -90.0f;
  float manPan_ = 0.0f, manTilt_ = -90.0f;

  bool play_ = false, trace_ = false, calib_ = false;
  bool raw_ = false;
  int anim_ = 0;          // étape de l'animation de démarrage (0 = aucune)
  int animWifi_ = 0;      // 0 = pas encore de résultat, 1 = connecté, -1 = pas de Wi-Fi
  uint32_t animMs_ = 0;   // début de la pause en cours (0 = en mouvement), ou de l'attente du Wi-Fi
  float rawPan_ = 0, rawTilt_ = 0;        // niveaux demandés
  float rawCurPan_ = 0, rawCurTilt_ = 0;  // niveaux en cours (déplacement à vitesse limitée)
  bool laserOn_ = false, gate_ = true;
  bool rest_ = false;        // au repos : le signal des servos peut être coupé
  uint32_t lastCmdMs_ = 0;   // dernier ordre manuel (visée, laser) : retour au repos automatique ensuite
  uint32_t laserOnMs_ = 0;
  int playPattern_ = 0;
  uint32_t playStartMs_ = 0, playDurMs_ = 0;
  int traceIdx_ = 0;
  float traceS_ = 0;  // avancement du tracé du contour : numéro du côté + fraction parcourue

  // Tour de la surface de jeu : centre et rayon au sol (m), tours par seconde, début (0 = en approche)
  bool ring_ = false;
  float ringX_ = 0, ringY_ = 1.0f, ringR_ = 0.5f, ringHz_ = 2.0f;
  uint32_t ringStartMs_ = 0;

  proie::Moteur moteur_;
  float centreX_ = 0, centreY_ = 1.0f;  // centre de la surface de jeu, au sol (m)
  float centrePan_ = 0, centreTilt_ = -60;  // le même, en angles

  int dutyPan_ = -1, dutyTilt_ = -1, dutyLaser_ = -1;
  uint32_t lastMovePan_ = 0, lastMoveTilt_ = 0;
  bool attachedPan_ = false, attachedTilt_ = false;
};

extern Turret turret;
