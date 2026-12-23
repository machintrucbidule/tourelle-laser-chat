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
constexpr float MECH_PAN_MIN = -90.0f, MECH_PAN_MAX = 90.0f;
constexpr float MECH_TILT_MIN = -90.0f, MECH_TILT_MAX = 30.0f;
// Tilt quand le servo est au neutre (1,5 ms) et position de repos
constexpr float TILT_ZERO = -45.0f;
constexpr float PARK_PAN = 0.0f, PARK_TILT = -90.0f;
// Vitesse max envoyée aux servos (°/s) et marge autour des zones interdites (°)
constexpr float VMAX = 450.0f;
constexpr float FORBID_MARGIN = 2.0f;

constexpr int MAX_SCHED = 12;
constexpr int N_PATTERNS = 7;  // 0 Mix, 1 Aléatoire, 2 Proie, 3 Balayage, 4 Cercle, 5 Huit, 6 Zigzag
constexpr int PATTERN_RANDOM = -1;  // "au hasard" dans un programme

struct Schedule {
  bool on = true;
  uint8_t days = 0x7F;  // bit 0 = lundi ... bit 6 = dimanche
  uint8_t hour = 18, minute = 0;
  int8_t pattern = PATTERN_RANDOM;
  uint8_t intensity = 50;  // %
  uint8_t duration = 5;    // minutes
  uint8_t jitter = 0;      // départ retardé au hasard de 0 à N minutes
};

struct Config {
  char wifiSsid[33] = "";
  char wifiPass[65] = "";
  char host[33] = "tourelle-laser";
  char tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";  // Europe/Paris

  // Calibration des servos
  float trimPan = 0, trimTilt = 0;      // °
  float gainPan = 100, gainTilt = 100;  // %
  bool invPan = false, invTilt = false;

  // Zone de jeu : rectangle par défaut, ou polygone de 3 à 8 points
  float rect[4] = {-60, 60, -85, -30};  // pan gauche, pan droite, tilt bas, tilt haut
  int zoneN = 0;
  float zone[16] = {0};
  // Zones interdites : 4 rectangles (panA, tiltA, panB, tiltB)
  uint8_t forbMask = 0;  // bits 0-3 : coin A appris, bits 4-7 : coin B appris
  float forb[16] = {0};

  // Réglages de jeu par défaut
  int pattern = 0;
  int intensity = 50;
  int duration = 10;
  int laserPower = 100;   // %
  int laserTimeout = 3;   // minutes en manuel, 0 = jamais

  bool setupDone = false;  // parcours de première configuration terminé

  int nSched = 0;
  Schedule sched[MAX_SCHED];
};

extern Config cfg;

bool configLoad();
bool configSave();
// Applique les clés présentes dans le JSON (fusion partielle)
void configFromJson(JsonVariantConst d, bool withWifi);
void configToJson(JsonDocument &d);
// Nom d'hôte valide : minuscules, chiffres, tirets, 1 à 32 caractères
String sanitizeHost(const char *in);
