#include "turret.h"
#include "config.h"
#include <driver/gpio.h>

Turret turret;

// LEDC : servos sur les canaux 0 et 1 (même timer, 50 Hz), laser sur le canal 2
static constexpr int SERVO_BITS = 14, LASER_BITS = 10;
static constexpr uint32_t DETACH_MS = 600;  // signal coupé après l'arrêt : silence au repos

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float rnd() { return (float) (esp_random() & 0xFFFFFF) / 16777215.0f; }

void Turret::begin() {
  ledcAttachChannel(PIN_PAN, 50, SERVO_BITS, 0);
  ledcAttachChannel(PIN_TILT, 50, SERVO_BITS, 1);
  // Laser 5 V : rouge sur 5V, bleu sur la broche, qui l'allume en passant à 0 (sortie inversée).
  // Drain ouvert : éteint, la broche est en l'air et aucun courant ne passe (en la tenant à 3,3 V il
  // resterait 1,7 V aux bornes du module, pile son seuil mesuré).
  ledcAttachChannel(PIN_LASER, 2000, LASER_BITS, 2);
  ledcOutputInvert(PIN_LASER, true);
  gpio_od_enable((gpio_num_t) PIN_LASER);
  ledcWrite(PIN_PAN, 0);
  ledcWrite(PIN_TILT, 0);
  ledcWrite(PIN_LASER, 0);
  // Le courant du laser passe par la broche : courant maximal
  gpio_set_drive_capability((gpio_num_t) PIN_LASER, GPIO_DRIVE_CAP_3);
  lastTick_ = millis();
}

uint32_t Turret::remainingS() const {
  if (!play_) return 0;
  uint32_t el = millis() - playStartMs_;
  return el >= playDurMs_ ? 0 : (playDurMs_ - el) / 1000;
}

bool Turret::playCenter(int where, float &pan, float &tilt) const {
  if (play_) {  // pendant un jeu : le centre réellement utilisé
    pan = centrePan_;
    tilt = centreTilt_;
    return true;
  }
  float pmin, pmax, tmin, tmax;
  zoneBounds(pmin, pmax, tmin, tmax);
  pan = (pmin + pmax) / 2;
  tilt = (tmin + tmax) / 2;
  if (cfg.zoneN >= 3) proie::centreZone(cfg.zoneN, cfg.zone, cfg.height, pan, tilt);
  if (where == WHERE_AIM) {  // la visée demandée (pendant un tour de surface, la tête n'y est pas)
    pan = manPan_;
    tilt = manTilt_;
  } else if (where >= 1 && where <= N_SPOTS && (cfg.spotMask & (1 << (where - 1)))) {
    pan = cfg.spots[2 * (where - 1)];
    tilt = cfg.spots[2 * (where - 1) + 1];
  } else if (where == WHERE_RANDOM) {
    return false;
  }
  if (tilt > -3.0f) tilt = -3.0f;  // jamais au-dessus de l'horizon
  return true;
}

// Le moteur de proie demande : ce point au sol (relatif au centre du jeu) est-il autorisé ?
bool Turret::permis(float x, float y, void *ctx) {
  Turret *self = (Turret *) ctx;
  float X = self->centreX_ + x, Y = self->centreY_ + y;
  if (Y < 0.03f) return false;  // sous le meuble ou derrière lui
  float p, t;
  proie::solVersAngles(X, Y, cfg.height, p, t);
  float p0, p1, t0, t1;
  course(p0, p1, t0, t1);
  if (p < p0 || p > p1 || t < t0 || t > t1) return false;
  return self->allowed(p, t);
}

void Turret::startPlay(int style, int intensity, int durationS, float surface, int where) {
  endRaw();
  anim_ = 0;
  if (style < 0 || style >= N_PATTERNS) style = (int) (rnd() * (N_PATTERNS - 0.001f));
  calib_ = false;
  trace_ = false;
  ring_ = false;
  playPattern_ = style;
  playDurMs_ = (uint32_t) constrain(durationS, 10, 900) * 1000UL;
  playStartMs_ = millis();

  // Centre de la surface de jeu : choisi, ou tiré au hasard dans la zone autorisée
  play_ = false;
  float cp, ct;
  if (!playCenter(where, cp, ct)) {
    float pmin, pmax, tmin, tmax;
    zoneBounds(pmin, pmax, tmin, tmax);
    tmax = min(tmax, -8.0f);
    for (int essai = 0; essai < 40; essai++) {
      float p = pmin + rnd() * (pmax - pmin), t = tmin + rnd() * max(tmax - tmin, 0.0f);
      if (allowed(p, t)) {
        cp = p;
        ct = t;
        break;
      }
    }
  }
  centrePan_ = cp;
  centreTilt_ = ct;
  proie::anglesVersSol(cp, ct, cfg.height, centreX_, centreY_);
  if (surface <= 0) surface = cfg.playSize;
  surface = clampf(surface, 0.3f, 6.0f);
  moteur_.demarrer(style, constrain(intensity, 10, 100) / 100.0f, surface / 2.0f, rnd, permis, this);

  play_ = true;
  setLaser(true);
}

void Turret::stop() {
  endRaw();
  anim_ = 0;
  play_ = false;
  trace_ = false;
  ring_ = false;
  setLaser(false);
  manPan_ = PARK_PAN;
  manTilt_ = PARK_TILT;
}

void Turret::aim(float pan, float tilt) {
  if (play_ || trace_) stop();
  endRaw();
  anim_ = 0;
  calib_ = false;
  ring_ = false;
  lastCmdMs_ = millis();
  float p0, p1, t0, t1;
  aimLimits(p0, p1, t0, t1);
  manPan_ = clampf(pan, p0, p1);
  manTilt_ = clampf(tilt, t0, t1);
}

void Turret::setLaser(bool on) {
  if (on && !laserOn_) laserOnMs_ = millis();
  if (on) {
    lastCmdMs_ = millis();
    anim_ = 0;
  }
  laserOn_ = on;
  writeLaser();
}

void Turret::setCalib(bool on) {
  if (on) {
    stop();
    calib_ = true;
  } else if (calib_) {
    calib_ = false;
    curPan_ = 0;
    curTilt_ = TILT_ZERO;
  }
}

void Turret::bootAnim() {
  stop();
  animWifi_ = 0;
  animMs_ = 0;
  anim_ = 1;
}

void Turret::wifiResult(bool connected) {
  animWifi_ = connected ? 1 : -1;
}

void Turret::setRaw(float levelPan, float levelTilt) {
  if (play_ || trace_) stop();
  anim_ = 0;
  calib_ = false;
  ring_ = false;
  if (!raw_) {
    rawCurPan_ = clampf(panLevel(curPan_), -1.0f, 1.0f);
    rawCurTilt_ = clampf(tiltLevel(curTilt_), -1.0f, 1.0f);
  }
  raw_ = true;
  lastCmdMs_ = millis();
  rawPan_ = clampf(levelPan, -1.0f, 1.0f);
  rawTilt_ = clampf(levelTilt, -1.0f, 1.0f);
}

// Fin du pilotage direct : la visée repart de là où sont les servos, d'après la calibration du moment
void Turret::endRaw() {
  if (!raw_) return;
  raw_ = false;
  curPan_ = manPan_ = panOf(rawCurPan_);
  curTilt_ = manTilt_ = tiltOf(rawCurTilt_);
}

float Turret::levelPan() const { return raw_ ? rawPan_ : clampf(panLevel(curPan_), -1.0f, 1.0f); }
float Turret::levelTilt() const { return raw_ ? rawTilt_ : clampf(tiltLevel(curTilt_), -1.0f, 1.0f); }

void Turret::traceZone() {
  stop();
  calib_ = false;
  traceIdx_ = 0;
  traceS_ = 0;
  trace_ = true;
  setLaser(true);
}

bool Turret::showSurface(int where, float surface) {
  if (play_ || calib_ || raw_) return false;
  if (trace_) stop();
  anim_ = 0;
  float cp, ct;
  if (!playCenter(where, cp, ct)) return false;
  proie::anglesVersSol(cp, ct, cfg.height, ringX_, ringY_);
  ringR_ = clampf(surface > 0 ? surface : cfg.playSize, 0.3f, 6.0f) / 2.0f;
  // Tours par seconde : aussi vite que les servos peuvent suivre (vitesse angulaire maximale sur le tour)
  float dmax = 0.1f, pp = 0, pt = 0;
  for (int i = 0; i <= 24; i++) {
    float a = i * 6.2832f / 24, p, t;
    proie::solVersAngles(ringX_ + ringR_ * cosf(a), max(ringY_ + ringR_ * sinf(a), 0.03f), cfg.height, p, t);
    if (i) dmax = max(dmax, sqrtf((p - pp) * (p - pp) + (t - pt) * (t - pt)));
    pp = p;
    pt = t;
  }
  ringHz_ = clampf(0.8f * VMAX / (24 * dmax), 1.0f, 6.0f);
  ringStartMs_ = 0;
  ring_ = true;
  return true;
}

void Turret::zoneBounds(float &pmin, float &pmax, float &tmin, float &tmax) const {
  if (cfg.zoneN >= 3) {
    pmin = pmax = cfg.zone[0];
    tmin = tmax = cfg.zone[1];
    for (int i = 1; i < cfg.zoneN; i++) {
      pmin = min(pmin, cfg.zone[2 * i]);
      pmax = max(pmax, cfg.zone[2 * i]);
      tmin = min(tmin, cfg.zone[2 * i + 1]);
      tmax = max(tmax, cfg.zone[2 * i + 1]);
    }
  } else {
    pmin = min(cfg.rect[0], cfg.rect[1]);
    pmax = max(cfg.rect[0], cfg.rect[1]);
    tmin = min(cfg.rect[2], cfg.rect[3]);
    tmax = max(cfg.rect[2], cfg.rect[3]);
  }
}

void Turret::aimLimits(float &p0, float &p1, float &t0, float &t1) const {
  course(p0, p1, t0, t1);
  if (cfg.zoneN >= 3) {
    float pmin, pmax, tmin, tmax;
    zoneBounds(pmin, pmax, tmin, tmax);
    p0 = fmaxf(p0, pmin);
    p1 = fminf(p1, pmax);
  }
}

bool Turret::allowed(float p, float t) const {
  return proie::autorise(p, t, cfg.zoneN >= 3 ? cfg.zoneN : 0, cfg.zone, cfg.rect, cfg.forbMask, cfg.forb, FORBID_MARGIN,
                         cfg.height);
}

void Turret::writeLaser() {
  int duty = 0;
  if ((laserOn_ || ring_) && gate_ && !calib_) duty = (int) ((1 << LASER_BITS) - 1) * constrain(cfg.laserPower, 5, 100) / 100;
  if (duty != dutyLaser_) {
    ledcWrite(PIN_LASER, duty);
    dutyLaser_ = duty;
  }
}

void Turret::writeServos() {
  const uint32_t now = millis();
  float lp, lt;
  if (calib_) {
    lp = lt = 0.0f;
  } else if (raw_) {
    lp = rawCurPan_;
    lt = rawCurTilt_;
  } else {
    // Angle -> niveau servo, d'après les repères de calibration
    lp = panLevel(curPan_);
    lt = tiltLevel(curTilt_);
  }
  lp = clampf(lp, -1.0f, 1.0f);
  lt = clampf(lt, -1.0f, 1.0f);
  // Impulsion 0,5 à 2,5 ms sur une période de 20 ms
  auto duty = [](float level) { return (int) ((1500.0f + level * 1000.0f) / 20000.0f * ((1 << SERVO_BITS) - 1)); };
  int dp = duty(lp), dt = duty(lt);
  if (dp != dutyPan_ || (calib_ && !attachedPan_)) {
    ledcWrite(PIN_PAN, dp);
    dutyPan_ = dp;
    lastMovePan_ = now;
    attachedPan_ = true;
  } else if (attachedPan_ && rest_ && !calib_ && now - lastMovePan_ > DETACH_MS) {
    ledcWrite(PIN_PAN, 0);
    attachedPan_ = false;
  }
  if (dt != dutyTilt_ || (calib_ && !attachedTilt_)) {
    ledcWrite(PIN_TILT, dt);
    dutyTilt_ = dt;
    lastMoveTilt_ = now;
    attachedTilt_ = true;
  } else if (attachedTilt_ && rest_ && !calib_ && now - lastMoveTilt_ > DETACH_MS) {
    ledcWrite(PIN_TILT, 0);
    attachedTilt_ = false;
  }
  // Le signal n'est coupé qu'en position de repos : tant qu'on vise, les servos tiennent leur position.
  // Un servo détaché le reste tant que sa consigne ne change pas.
}

void Turret::tick() {
  const uint32_t now = millis();
  if (now - lastTick_ < 20) return;
  // Pas de temps réel (borné) : le serveur web peut retarder un tour de boucle
  const float dt = min((now - lastTick_) / 1000.0f, 0.1f);
  lastTick_ = now;

  rest_ = false;
  // Oublié en visée manuelle (laser allumé ou tête ailleurs qu'au repos) : retour au repos automatique
  const bool oublie = cfg.laserTimeout > 0 && now - lastCmdMs_ > (uint32_t) cfg.laserTimeout * 60000UL;
  if (calib_) {
    gate_ = false;
    writeLaser();
    // Servos maintenus au neutre (pas de coupure du signal en calibration)
    writeServos();
    return;
  }

  if (raw_) {
    // Réglage de la pièce : servos pilotés directement, laser libre
    if (oublie) {
      stop();
      return;
    }
    const float pas = 1.7f * dt;  // environ 150 °/s
    rawCurPan_ += clampf(rawPan_ - rawCurPan_, -pas, pas);
    rawCurTilt_ += clampf(rawTilt_ - rawCurTilt_, -pas, pas);
    gate_ = true;
    writeLaser();
    writeServos();
    return;
  }

  float tgtPan = manPan_, tgtTilt = manTilt_;
  float speed = 150.0f;  // °/s en manuel
  bool gate = true;

  if (trace_) {
    // Tracé du contour de la zone autorisée, deux tours. Avec des coins : chaque côté est une droite au
    // sol, que le point suit en continu (près du pied du meuble il ralentit, le temps que la tête pivote).
    // Sans coins : le rectangle, en angles.
    const int zn = cfg.zoneN >= 3 ? cfg.zoneN : 0;
    if (zn) {
      const int k = (int) traceS_ % zn, j = (k + 1) % zn;
      float xa, ya, xb, yb;
      proie::anglesVersSol(cfg.zone[2 * k], cfg.zone[2 * k + 1], cfg.height, xa, ya);
      proie::anglesVersSol(cfg.zone[2 * j], cfg.zone[2 * j + 1], cfg.height, xb, yb);
      const float u = traceS_ - floorf(traceS_);
      const float x = xa + (xb - xa) * u, y = ya + (yb - ya) * u;
      proie::solVersAngles(x, y, cfg.height, tgtPan, tgtTilt);
      speed = VMAX;
      // On n'avance que si la tête suit : vitesse au sol de 1 m/s, réduite près de la tourelle
      float du = tgtPan - curPan_, dv = tgtTilt - curTilt_;
      if (du * du + dv * dv < 16.0f) {
        const float v = clampf(2.0f * hypotf(x, y), 0.03f, 1.0f);
        traceS_ += v * dt / fmaxf(hypotf(xb - xa, yb - ya), 0.05f);
        if (traceS_ >= 2.0f * zn) {
          stop();
          return;
        }
      }
    } else {
      float pmin, pmax, tmin, tmax;
      zoneBounds(pmin, pmax, tmin, tmax);
      const int k = traceIdx_ % 4;
      tgtPan = (k == 0 || k == 3) ? pmin : pmax;
      tgtTilt = (k < 2) ? tmin : tmax;
      speed = 60.0f;
      float du = tgtPan - curPan_, dv = tgtTilt - curTilt_;
      if (du * du + dv * dv < 0.5f) {
        if (++traceIdx_ > 8) {
          stop();
          return;
        }
      }
    }
  } else if (ring_) {
    // Tour de la surface de jeu : approche laser éteint, puis 1,5 s de tours rapides
    const float el = ringStartMs_ ? (now - ringStartMs_) / 1000.0f : 0.0f;
    if (el >= 1.5f) {
      ring_ = false;
    } else {
      const float a = 6.2832f * ringHz_ * el;
      proie::solVersAngles(ringX_ + ringR_ * cosf(a), max(ringY_ + ringR_ * sinf(a), 0.03f), cfg.height, tgtPan,
                           tgtTilt);
      speed = VMAX;
      if (!ringStartMs_) {
        gate = false;
        float du = tgtPan - curPan_, dv = tgtTilt - curTilt_;
        if (du * du + dv * dv < 1.0f) ringStartMs_ = now;
      }
    }
  } else if (play_) {
    if (now - playStartMs_ >= playDurMs_) {
      stop();
      return;
    }
    // La proie vit au sol, en mètres ; on la suit avec les servos
    proie::Sortie s = moteur_.pas(dt);
    proie::solVersAngles(centreX_ + s.x, centreY_ + s.y, cfg.height, tgtPan, tgtTilt);
    speed = VMAX;
    gate = s.visible;
  } else if (anim_) {
    // Animation de démarrage, laser éteint. Étapes : 1 repos, 2 en face, 3 attente du Wi-Fi,
    // 4 à gauche, 5 à droite, 6 retour au repos.
    static const float cible[7][2] = {{0, 0}, {PARK_PAN, PARK_TILT}, {0, 0}, {0, 0}, {-45, 0}, {45, 0}, {PARK_PAN, PARK_TILT}};
    static const uint16_t pause[7] = {0, 1000, 300, 0, 400, 400, 0};  // 1 s au départ : le servo rejoint le repos
    tgtPan = cible[anim_][0];
    tgtTilt = cible[anim_][1];
    speed = 90.0f;
    gate = false;
    const bool arrive = fabsf(curPan_ - tgtPan) < 0.5f && fabsf(curTilt_ - tgtTilt) < 0.5f;
    if (anim_ == 3) {
      // En face, on attend le résultat du Wi-Fi (40 s au plus)
      if (!animMs_) animMs_ = now;
      if (animWifi_ > 0) anim_ = 4, animMs_ = 0;
      else if (animWifi_ < 0 || now - animMs_ > 40000) anim_ = 6, animMs_ = 0;
    } else if (arrive) {
      if (!animMs_) animMs_ = now;
      if (now - animMs_ >= pause[anim_]) {
        anim_ = anim_ == 6 ? 0 : anim_ + 1;
        animMs_ = 0;
      }
    }
    manPan_ = PARK_PAN;
    manTilt_ = PARK_TILT;
    lastCmdMs_ = now;
  } else {
    const bool auRepos = manPan_ == PARK_PAN && manTilt_ == PARK_TILT;
    if (oublie && (laserOn_ || !auRepos)) stop();
    rest_ = auRepos && !laserOn_ && fabsf(curPan_ - manPan_) < 0.01f && fabsf(curTilt_ - manTilt_) < 0.01f;
  }

  float p0, p1, t0, t1;
  course(p0, p1, t0, t1);
  tgtPan = clampf(tgtPan, p0, p1);
  tgtTilt = clampf(tgtTilt, t0, t1);

  // Déplacement en ligne droite à vitesse angulaire limitée
  float dp = tgtPan - curPan_, dtl = tgtTilt - curTilt_;
  float dist = sqrtf(dp * dp + dtl * dtl);
  float step = speed * dt;
  if (dist > step && dist > 0.0f) {
    dp *= step / dist;
    dtl *= step / dist;
  }
  curPan_ += dp;
  curTilt_ += dtl;

  // Pendant un jeu : faisceau coupé quand la proie se cache, hors zone de jeu et en zone interdite
  if (play_ || ring_) gate = gate && allowed(curPan_, curTilt_);
  gate_ = gate;
  writeLaser();
  writeServos();
}
