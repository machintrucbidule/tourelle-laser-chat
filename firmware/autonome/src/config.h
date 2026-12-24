// Réglages persistants de la tourelle (fichier /config.json sur LittleFS)
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#ifndef FW_VERSION
#define FW_VERSION "0.0.0-dev"
#endif
#ifndef OTA_REPO
#define OTA_REPO ""
#endif

// Brochage (identique à la version ESPHome)
constexpr int PIN_PAN = 18;
constexpr int PIN_TILT = 19;
constexpr int PIN_LASER = 20;

// Butées mécaniques (pan 0 = droit devant ; tilt 0 = horizontal, -90 = vers le bas)
// Bornes absolues ; la course réelle vient en plus de la calibration des servos (voir course())
constexpr float MECH_PAN_MIN = -135.0f, MECH_PAN_MAX = 135.0f;
constexpr float MECH_TILT_MIN = -90.0f, MECH_TILT_MAX = 30.0f;
// Tilt quand le servo est au neutre (1,5 ms) et position de repos
constexpr float TILT_ZERO = -45.0f;
constexpr float PARK_PAN = 0.0f, PARK_TILT = -90.0f;
// Vitesse max envoyée aux servos (°/s) et marge autour des zones interdites (°)
constexpr float VMAX = 450.0f;
constexpr float FORBID_MARGIN = 2.0f;

constexpr int MAX_SCHED = 12;
constexpr int N_PATTERNS = 4;  // styles de jeu : 0 Proie, 1 Calme, 2 Nerveux, 3 Cache-cache
constexpr int PATTERN_RANDOM = -1;  // "au hasard" dans un programme
// Où placer le centre de la surface de jeu
constexpr int WHERE_RANDOM = -1;  // au hasard dans la zone autorisée
constexpr int WHERE_ZONE = 0;     // centre de la zone autorisée
constexpr int N_SPOTS = 4;        // 1..4 : emplacements enregistrés
constexpr int WHERE_AIM = 9;      // visée actuelle (lancement à la main)

struct Schedule {
  bool on = true;
  uint8_t days = 0x7F;  // bit 0 = lundi ... bit 6 = dimanche
  uint8_t hour = 18, minute = 0;
  int8_t pattern = PATTERN_RANDOM;
  uint8_t intensity = 50;  // %
  uint16_t duration = 120; // secondes (10 à 900)
  uint8_t jitter = 0;      // départ retardé au hasard de 0 à N minutes
  float size = 0;          // surface de jeu en mètres (0 = réglage général)
  int8_t where = 0;        // centre du jeu : voir WHERE_*
};

struct Config {
  char wifiSsid[33] = "";
  char wifiPass[65] = "";
  char host[33] = "laser";
  char tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Paris

  // Calibration des servos
  // Calibration par repères visés : niveau du servo (-1..1 = impulsion de 0,5 à 2,5 ms) quand la
  // tourelle vise chaque repère. Le sens de rotation s'en déduit.
  // Par défaut : le sens et la course mesurés sur cette tourelle (servo MG90S monté tête en bas : il tourne
  // à l'envers, et de 1,13 fois la course théorique). « Régler ma pièce » les remesure.
  float calPan[2] = {0.887f, -0.887f};  // pile à gauche (pan -90), pile à droite (pan +90)
  float calTilt[2] = {-0.5f, 0.5f};   // pied du meuble (tilt -90), horizontale (tilt 0)

  // Zone de jeu : rectangle par défaut, ou polygone de 3 à 8 points
  float rect[4] = {-60, 60, -85, -30};  // pan gauche, pan droite, tilt bas, tilt haut
  int zoneN = 0;
  float zone[16] = {0};
  // Zones interdites : 4 rectangles (panA, tiltA, panB, tiltB)
  uint8_t forbMask = 0;  // bits 0-3 : coin A appris, bits 4-7 : coin B appris
  float forb[16] = {0};

  // Surface de jeu : diamètre au sol (m), hauteur de la tourelle (m), centre par défaut,
  // et jusqu'à 4 emplacements enregistrés (pan, tilt)
  float playSize = 1.5f;
  float height = 2.0f;
  int where = WHERE_RANDOM;
  uint8_t spotMask = 0;
  float spots[2 * N_SPOTS] = {0};
  char spotNames[N_SPOTS][17] = {"", "", "", ""};

  // Réglages de jeu par défaut
  int pattern = 0;
  int intensity = 50;
  int duration = 120;     // secondes (10 à 900)
  int laserPower = 70;    // %
  int laserTimeout = 3;   // minutes en manuel, 0 = jamais

  bool setupDone = false;  // parcours de première configuration terminé

  int nSched = 0;
  Schedule sched[MAX_SCHED];
};

extern Config cfg;

// Course réelle de la tourelle : tout ce que les servos atteignent entre 0,5 et 2,5 ms d'impulsion,
// d'après leur calibration, dans les bornes absolues.
// Angle <-> niveau du servo : une droite qui passe par les deux repères de chaque axe.
inline float panLevel(float pan) { return cfg.calPan[0] + (pan + 90.0f) / 180.0f * (cfg.calPan[1] - cfg.calPan[0]); }
inline float tiltLevel(float tilt) { return cfg.calTilt[0] + (tilt + 90.0f) / 90.0f * (cfg.calTilt[1] - cfg.calTilt[0]); }
inline float panOf(float level) { return -90.0f + (level - cfg.calPan[0]) / (cfg.calPan[1] - cfg.calPan[0]) * 180.0f; }
inline float tiltOf(float level) { return -90.0f + (level - cfg.calTilt[0]) / (cfg.calTilt[1] - cfg.calTilt[0]) * 90.0f; }
// Deux repères trop proches l'un de l'autre ne font pas une calibration
inline bool calPanOk(float a, float b) { return fabsf(b - a) >= 0.8f && fabsf(b - a) <= 3.0f; }
inline bool calTiltOk(float a, float b) { return fabsf(b - a) >= 0.4f && fabsf(b - a) <= 1.5f; }
inline void course(float &p0, float &p1, float &t0, float &t1) {
  const float pa = panOf(-1.0f), pb = panOf(1.0f), ta = tiltOf(-1.0f), tb = tiltOf(1.0f);
  p0 = fmaxf(MECH_PAN_MIN, fminf(pa, pb));
  p1 = fminf(MECH_PAN_MAX, fmaxf(pa, pb));
  t0 = fmaxf(MECH_TILT_MIN, fminf(ta, tb));
  t1 = fminf(MECH_TILT_MAX, fmaxf(ta, tb));
}

bool configLoad();
bool configSave();
// Applique les clés présentes dans le JSON (fusion partielle)
void configFromJson(JsonVariantConst d, bool withWifi);
void configToJson(JsonDocument &d);
// Nom d'hôte valide : minuscules, chiffres, tirets, 1 à 32 caractères
String sanitizeHost(const char *in);
