// Moteur de mouvement : servos pan/tilt, laser, motifs de jeu, zones
#pragma once
#include <Arduino.h>

class Turret {
 public:
  void begin();
  void tick();  // à appeler en boucle ; travaille à 50 Hz

  // pattern : 0..6, ou -1 pour "au hasard"
  void startPlay(int pattern, int intensity, int durationMin);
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

 private:
  bool allowed(float p, float t) const;
  void zoneBounds(float &pmin, float &pmax, float &tmin, float &tmax) const;
  void writeServos();
  void writeLaser();

  uint32_t lastTick_ = 0;
  float curPan_ = PARK_PAN_, curTilt_ = PARK_TILT_;
  float manPan_ = PARK_PAN_, manTilt_ = PARK_TILT_;
  static constexpr float PARK_PAN_ = 0.0f, PARK_TILT_ = -90.0f;

  bool play_ = false, trace_ = false, calib_ = false;
  bool laserOn_ = false, gate_ = true;
  uint32_t laserOnMs_ = 0;
  int playPattern_ = 0, playIntensity_ = 50;
  uint32_t playStartMs_ = 0, playDurMs_ = 0;
  int traceIdx_ = 0;

  float phase_ = 0, u_ = 0.5f, v_ = 0.5f, wpSpeed_ = 120;
  bool wpWaiting_ = false;
  uint32_t wpHoldUntil_ = 0;
  int mixPattern_ = 1;
  uint32_t mixUntil_ = 0;

  int dutyPan_ = -1, dutyTilt_ = -1, dutyLaser_ = -1;
  uint32_t lastMovePan_ = 0, lastMoveTilt_ = 0;
  bool attachedPan_ = false, attachedTilt_ = false;
};

extern Turret turret;
