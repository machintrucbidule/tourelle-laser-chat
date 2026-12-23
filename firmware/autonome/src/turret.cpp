#include "turret.h"
#include "config.h"
#include <driver/gpio.h>

Turret turret;

// LEDC : servos sur les canaux 0 et 1 (même timer, 50 Hz), laser sur le canal 2
static constexpr int SERVO_BITS = 14, LASER_BITS = 10;
static constexpr uint32_t DETACH_MS = 600;  // signal coupé après l'arrêt : silence au repos

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float rnd() { return (float)(esp_random() & 0xFFFFFF) / 16777215.0f; }
// Onde triangulaire 0..1 de période 2*pi
static float tri(float x) {
  float f = x / 6.2831853f;
  f -= floorf(f);
  return f < 0.5f ? 2.0f * f : 2.0f - 2.0f * f;
}

void Turret::begin() {
  ledcAttachChannel(PIN_PAN, 50, SERVO_BITS, 0);
  ledcAttachChannel(PIN_TILT, 50, SERVO_BITS, 1);
  ledcAttachChannel(PIN_LASER, 2000, LASER_BITS, 2);
  ledcWrite(PIN_PAN, 0);
  ledcWrite(PIN_TILT, 0);
  ledcWrite(PIN_LASER, 0);
  // Laser branché en direct sur la broche : courant maximal
  gpio_set_drive_capability((gpio_num_t)PIN_LASER, GPIO_DRIVE_CAP_3);
  lastTick_ = millis();
}

uint32_t Turret::remainingS() const {
  if (!play_) return 0;
  uint32_t el = millis() - playStartMs_;
  return el >= playDurMs_ ? 0 : (playDurMs_ - el) / 1000;
}

void Turret::startPlay(int pattern, int intensity, int durationMin) {
  if (pattern < 0 || pattern >= N_PATTERNS) pattern = 1 + (int)(rnd() * 5.999f);
  calib_ = false;
  trace_ = false;
  playPattern_ = pattern;
  playIntensity_ = constrain(intensity, 10, 100);
  playDurMs_ = (uint32_t)constrain(durationMin, 1, 30) * 60000UL;
  playStartMs_ = millis();
  wpWaiting_ = false;
  wpHoldUntil_ = 0;
  mixUntil_ = 0;
  play_ = true;
  setLaser(true);
}

void Turret::stop() {
  play_ = false;
  trace_ = false;
  setLaser(false);
  manPan_ = PARK_PAN;
  manTilt_ = PARK_TILT;
}

void Turret::aim(float pan, float tilt) {
  if (play_ || trace_) stop();
  calib_ = false;
  manPan_ = clampf(pan, MECH_PAN_MIN, MECH_PAN_MAX);
  manTilt_ = clampf(tilt, MECH_TILT_MIN, MECH_TILT_MAX);
}

void Turret::setLaser(bool on) {
  if (on && !laserOn_) laserOnMs_ = millis();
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

void Turret::traceZone() {
  stop();
  calib_ = false;
  traceIdx_ = 0;
  trace_ = true;
  setLaser(true);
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

// Vrai si le laser a le droit d'éclairer ce point pendant un jeu
bool Turret::allowed(float p, float t) const {
  float pmin, pmax, tmin, tmax;
  zoneBounds(pmin, pmax, tmin, tmax);
  if (p < pmin - 0.01f || p > pmax + 0.01f || t < tmin - 0.01f || t > tmax + 0.01f) return false;
  const int n = cfg.zoneN >= 3 ? cfg.zoneN : 0;
  if (n) {
    bool inside = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
      float pi = cfg.zone[2 * i], ti = cfg.zone[2 * i + 1];
      float pj = cfg.zone[2 * j], tj = cfg.zone[2 * j + 1];
      if (((ti > t) != (tj > t)) && (p < (pj - pi) * (t - ti) / (tj - ti) + pi)) inside = !inside;
    }
    if (!inside) return false;
  }
  for (int i = 0; i < 4; i++) {
    if ((cfg.forbMask & (1 << i)) && (cfg.forbMask & (16 << i))) {
      float a = cfg.forb[4 * i], b = cfg.forb[4 * i + 2];
      float c = cfg.forb[4 * i + 1], d = cfg.forb[4 * i + 3];
      if (p >= min(a, b) - FORBID_MARGIN && p <= max(a, b) + FORBID_MARGIN &&
          t >= min(c, d) - FORBID_MARGIN && t <= max(c, d) + FORBID_MARGIN)
        return false;
    }
  }
  return true;
}

void Turret::writeLaser() {
  int duty = 0;
  if (laserOn_ && gate_ && !calib_) duty = (int)((1 << LASER_BITS) - 1) * constrain(cfg.laserPower, 5, 100) / 100;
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
  } else {
    // Angle -> niveau servo (-1..1 = -90°..+90° autour du neutre)
    lp = (cfg.invPan ? -1.0f : 1.0f) * (curPan_ + cfg.trimPan) / 90.0f * cfg.gainPan / 100.0f;
    lt = (cfg.invTilt ? -1.0f : 1.0f) * (curTilt_ - TILT_ZERO + cfg.trimTilt) / 90.0f * cfg.gainTilt / 100.0f;
  }
  lp = clampf(lp, -1.0f, 1.0f);
  lt = clampf(lt, -1.0f, 1.0f);
  // Impulsion 0,5 à 2,5 ms sur une période de 20 ms
  auto duty = [](float level) { return (int)((1500.0f + level * 1000.0f) / 20000.0f * ((1 << SERVO_BITS) - 1)); };
  int dp = duty(lp), dt = duty(lt);
  if (dp != dutyPan_) {
    ledcWrite(PIN_PAN, dp);
    dutyPan_ = dp;
    lastMovePan_ = now;
    attachedPan_ = true;
  } else if (attachedPan_ && !calib_ && now - lastMovePan_ > DETACH_MS) {
    ledcWrite(PIN_PAN, 0);
    attachedPan_ = false;
  }
  if (dt != dutyTilt_) {
    ledcWrite(PIN_TILT, dt);
    dutyTilt_ = dt;
    lastMoveTilt_ = now;
    attachedTilt_ = true;
  } else if (attachedTilt_ && !calib_ && now - lastMoveTilt_ > DETACH_MS) {
    ledcWrite(PIN_TILT, 0);
    attachedTilt_ = false;
  }
  // Un servo détaché doit être réattaché si la consigne revient à la même valeur plus tard
  if (!attachedPan_) dutyPan_ = -1;
  if (!attachedTilt_) dutyTilt_ = -1;
}

void Turret::tick() {
  const uint32_t now = millis();
  if (now - lastTick_ < 20) return;
  // Pas de temps réel (borné) : le serveur web peut retarder un tour de boucle
  const float dt = min((now - lastTick_) / 1000.0f, 0.1f);
  lastTick_ = now;

  if (calib_) {
    gate_ = false;
    writeLaser();
    // Servos maintenus au neutre (pas de coupure du signal en calibration)
    writeServos();
    return;
  }

  float pmin, pmax, tmin, tmax;
  zoneBounds(pmin, pmax, tmin, tmax);
  auto toPan = [&](float u) { return pmin + u * (pmax - pmin); };
  auto toTilt = [&](float v) { return tmin + v * (tmax - tmin); };

  float tgtPan = manPan_, tgtTilt = manTilt_;
  float speed = 150.0f;  // °/s en manuel
  bool gate = true;

  if (trace_) {
    // Tracé du contour de la zone de jeu, deux tours
    const int zn = cfg.zoneN >= 3 ? cfg.zoneN : 0;
    const int n = zn ? zn : 4;
    const int k = traceIdx_ % n;
    if (zn) {
      tgtPan = cfg.zone[2 * k];
      tgtTilt = cfg.zone[2 * k + 1];
    } else {
      tgtPan = (k == 0 || k == 3) ? pmin : pmax;
      tgtTilt = (k < 2) ? tmin : tmax;
    }
    speed = 60.0f;
    float du = tgtPan - curPan_, dv = tgtTilt - curTilt_;
    if (du * du + dv * dv < 0.5f) {
      if (++traceIdx_ > 2 * n) {
        stop();
        return;
      }
    }
  } else if (play_) {
    if (now - playStartMs_ >= playDurMs_) {
      stop();
      return;
    }
    const float k = clampf(playIntensity_ / 100.0f, 0.1f, 1.0f);
    int pat = playPattern_;
    if (pat == 0) {
      // Mix : change de motif tout seul toutes les 15 à 40 s
      if (now >= mixUntil_) {
        mixPattern_ = 1 + (int)(rnd() * 5.999f);
        mixUntil_ = now + 15000 + (uint32_t)(rnd() * 25000.0f);
        wpWaiting_ = false;
        wpHoldUntil_ = 0;
      }
      pat = mixPattern_;
    }
    phase_ += dt * (0.4f + 2.4f * k);
    if (phase_ > 6283.0f) phase_ -= 6283.0f;
    const float ph = phase_;
    float u = u_, v = v_;
    speed = VMAX;

    if (pat == 1 || pat == 2) {
      // Points de passage : "Aléatoire" (1) et "Proie" (2), tirés en zone autorisée
      float du = toPan(u) - curPan_, dv = toTilt(v) - curTilt_;
      bool reached = (du * du + dv * dv) < 2.0f;
      if (reached && !wpWaiting_) {
        wpWaiting_ = true;
        float pause = (pat == 1) ? rnd() * 350.0f : (250.0f + rnd() * 1500.0f) / (0.5f + k);
        wpHoldUntil_ = now + (uint32_t)pause;
      }
      if (wpWaiting_ && now >= wpHoldUntil_) {
        wpWaiting_ = false;
        // La proie détale (30 %) ou fait un petit bond hésitant
        const bool dash = (pat == 1) || (rnd() < 0.3f);
        for (int tries = 0; tries < 30; tries++) {
          float nu, nv;
          if (dash) {
            nu = rnd();
            nv = rnd();
          } else {
            nu = clampf(u + (rnd() - 0.5f) * 0.35f, 0.0f, 1.0f);
            nv = clampf(v + (rnd() - 0.5f) * 0.35f, 0.0f, 1.0f);
          }
          if (allowed(toPan(nu), toTilt(nv))) {
            u = nu;
            v = nv;
            break;
          }
        }
        if (pat == 1) wpSpeed_ = 40.0f + 280.0f * k;
        else if (dash) wpSpeed_ = VMAX;
        else wpSpeed_ = 60.0f + 200.0f * k;
      }
      speed = wpSpeed_;
    } else if (pat == 3) {  // Balayage gauche-droite, la hauteur dérive lentement
      u = tri(ph * 0.6f);
      v = 0.5f + 0.45f * sinf(ph * 0.13f);
    } else if (pat == 4) {  // Cercle dont le rayon respire
      float r = 0.28f + 0.18f * sinf(ph * 0.21f);
      u = 0.5f + r * cosf(ph);
      v = 0.5f + r * sinf(ph);
    } else if (pat == 5) {  // Huit couché
      u = 0.5f + 0.46f * sinf(ph);
      v = 0.5f + 0.40f * sinf(2.0f * ph);
    } else {  // Zigzag
      u = tri(ph * 1.1f);
      v = tri(ph * 0.12f);
    }
    u_ = u;
    v_ = v;
    tgtPan = toPan(u);
    tgtTilt = toTilt(v);
  } else if (laserOn_ && cfg.laserTimeout > 0 && now - laserOnMs_ > (uint32_t)cfg.laserTimeout * 60000UL) {
    // Laser oublié allumé en manuel
    setLaser(false);
  }

  tgtPan = clampf(tgtPan, MECH_PAN_MIN, MECH_PAN_MAX);
  tgtTilt = clampf(tgtTilt, MECH_TILT_MIN, MECH_TILT_MAX);

  // Déplacement en ligne droite à vitesse limitée
  float dp = tgtPan - curPan_, dtl = tgtTilt - curTilt_;
  float dist = sqrtf(dp * dp + dtl * dtl);
  float step = speed * dt;
  if (dist > step && dist > 0.0f) {
    dp *= step / dist;
    dtl *= step / dist;
  }
  curPan_ += dp;
  curTilt_ += dtl;

  // Pendant un jeu : faisceau coupé hors zone de jeu et en zone interdite
  if (play_) gate = allowed(curPan_, curTilt_);
  gate_ = gate;
  writeLaser();
  writeServos();
}
