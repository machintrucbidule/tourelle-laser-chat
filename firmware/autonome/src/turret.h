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
  void traceZone();

  bool playing() const { return play_; }
  bool tracing() const { return trace_; }
  bool calib() const { return calib_; }
  bool laser() const { return laserOn_; }
  bool busy() const { return play_ || trace_ || calib_; }
  float pan() const { return curPan_; }
  float tilt() const { return curTilt_; }
  int pattern() const { return playPattern_; }
  uint32_t remainingS() const;

  // Centre de la surface de jeu, en angles, pour le choix donné. Faux si le choix est « au hasard »
  // et qu'aucun jeu n'est en cours (il n'y a alors pas encore de centre).
  bool playCenter(int where, float &pan, float &tilt) const;
  // Vrai si le laser a le droit d'éclairer ce point pendant un jeu
  bool allowed(float p, float t) const;

 private:
  void zoneBounds(float &pmin, float &pmax, float &tmin, float &tmax) const;
  void writeServos();
  void writeLaser();
  static bool permis(float x, float y, void *ctx);

  uint32_t lastTick_ = 0;
  float curPan_ = 0.0f, curTilt_ = -90.0f;
  float manPan_ = 0.0f, manTilt_ = -90.0f;

  bool play_ = false, trace_ = false, calib_ = false;
  bool laserOn_ = false, gate_ = true;
  uint32_t laserOnMs_ = 0;
  int playPattern_ = 0;
  uint32_t playStartMs_ = 0, playDurMs_ = 0;
  int traceIdx_ = 0;

  proie::Moteur moteur_;
  float centreX_ = 0, centreY_ = 1.0f;  // centre de la surface de jeu, au sol (m)
  float centrePan_ = 0, centreTilt_ = -60;  // le même, en angles

  int dutyPan_ = -1, dutyTilt_ = -1, dutyLaser_ = -1;
  uint32_t lastMovePan_ = 0, lastMoveTilt_ = 0;
  bool attachedPan_ = false, attachedTilt_ = false;
};

extern Turret turret;
