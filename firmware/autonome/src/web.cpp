#include "web.h"
#include "config.h"
#include "icon.h"
#include "ota.h"
#include "turret.h"
#include "ui.h"
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>

bool pendingReboot = false;
int pendingOta = 0;

static WebServer server(80);
static DNSServer dns;
static bool ap = false;

static void sendJson(JsonDocument &d) {
  String s;
  serializeJson(d, s);
  server.send(200, "application/json", s);
}
static void sendConfig() {
  JsonDocument d;
  configToJson(d);
  // Limites de la visée manuelle (course des servos, angles de la pièce), pour la carte de Zones
  float p0, p1, t0, t1;
  turret.aimLimits(p0, p1, t0, t1);
  JsonArray l = d["lim"].to<JsonArray>();
  l.add(p0);
  l.add(p1);
  l.add(t0);
  l.add(t1);
  sendJson(d);
}
static void sendOk() { server.send(200, "application/json", "{\"ok\":true}"); }
static void sendError(const char *msg) {
  JsonDocument e;
  e["error"] = msg;
  String out;
  serializeJson(e, out);
  server.send(400, "application/json", out);
}
static bool body(JsonDocument &d) {
  if (deserializeJson(d, server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"JSON invalide\"}");
    return false;
  }
  return true;
}

static void handleState() {
  JsonDocument d;
  d["version"] = FW_VERSION;
  d["latest"] = otaLatest;
  d["updStatus"] = otaStatus;
  d["playing"] = turret.playing();
  d["tracing"] = turret.tracing();
  d["calib"] = turret.calib();
  d["raw"] = turret.raw();
  d["lvPan"] = turret.levelPan();
  d["lvTilt"] = turret.levelTilt();
  d["laser"] = turret.laser();
  d["pattern"] = turret.pattern();
  d["remaining"] = turret.remainingS();
  float cp, ct;
  if (turret.playCenter(cfg.where, cp, ct)) {
    d["centerPan"] = roundf(cp * 10) / 10;
    d["centerTilt"] = roundf(ct * 10) / 10;
  }
  d["pan"] = roundf(turret.pan() * 10) / 10;
  d["tilt"] = roundf(turret.tilt() * 10) / 10;
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm t;
    localtime_r(&now, &t);
    char buf[6];
    snprintf(buf, sizeof buf, "%02d:%02d", t.tm_hour, t.tm_min);
    d["time"] = buf;
    d["wday"] = (t.tm_wday + 6) % 7;  // 0 = lundi
  }
  d["ssid"] = WiFi.SSID();
  d["ip"] = WiFi.localIP().toString();
  d["rssi"] = WiFi.RSSI();
  d["host"] = cfg.host;
  sendJson(d);
}

static void handleConfigPost() {
  JsonDocument d;
  if (!body(d)) return;
  // Wi-Fi et nom d'hôte passent par /api/wifi et /api/network (redémarrage)
  d.remove("host");
  d.remove("tz");
  configFromJson(d, false);
  configSave();
  sendConfig();
}

static void handlePlay() {
  JsonDocument d;
  if (!body(d)) return;
  turret.startPlay(d["pattern"] | cfg.pattern, d["intensity"] | cfg.intensity, d["duration"] | cfg.duration,
                   d["size"] | 0.0f, d["where"] | cfg.where);
  sendOk();
}

// Montre la surface de jeu au laser (appelé quand on change sa taille ou son endroit)
static void handleSurface() {
  JsonDocument d;
  if (!body(d)) return;
  turret.showSurface(d["where"] | cfg.where, d["size"] | cfg.playSize);
  sendOk();
}

static void handleAim() {
  JsonDocument d;
  if (!body(d)) return;
  turret.aim(d["pan"] | turret.pan(), d["tilt"] | turret.tilt());
  sendOk();
}

static void handleLaser() {
  JsonDocument d;
  if (!body(d)) return;
  if (turret.playing() || turret.tracing()) turret.stop();
  turret.setLaser(d["on"] | false);
  sendOk();
}

static void handleCalib() {
  JsonDocument d;
  if (!body(d)) return;
  turret.setCalib(d["on"] | false);
  sendOk();
}

// Calibration par repères : pilotage direct des servos, en niveaux (-1..1)
static void handleRaw() {
  JsonDocument d;
  if (!body(d)) return;
  turret.setRaw(d["pan"] | turret.levelPan(), d["tilt"] | turret.levelTilt());
  sendOk();
}

// La pièce, réglée d'un bloc : le pied du meuble puis ses angles, visés en pilotage direct (niveaux des
// servos). Le pied du meuble donne la verticale ; les deux premiers angles (à gauche puis à droite de la
// tourelle) orientent la carte ; tous les angles forment la zone autorisée.
// {"down":[niveauPan,niveauTilt],"pts":[[niveauPan,niveauTilt],...]} (3 à 8 angles)
static void handleRoom() {
  JsonDocument d;
  if (!body(d)) return;
  JsonArrayConst dn = d["down"], pts = d["pts"];
  const int n = pts.size();
  if (dn.size() != 2 || n < 3 || n > 8) return sendError("Il faut le pied du meuble et 3 à 8 angles");
  const float oP[2] = {cfg.calPan[0], cfg.calPan[1]}, oT[2] = {cfg.calTilt[0], cfg.calTilt[1]};
  const float dP = dn[0], dT = dn[1];

  // Bas/haut : zéro au pied du meuble, échelle gardée. Le sens : les angles sont plus haut que lui.
  float sT = oT[1] - oT[0];
  int plusHaut = 0;
  for (int i = 0; i < n; i++) plusHaut += ((float) pts[i][1] - dT) * sT > 0 ? 1 : -1;
  if (plusHaut < 0) sT = -sT;
  cfg.calTilt[0] = dT;
  cfg.calTilt[1] = dT + sT;
  for (int i = 0; i < n; i++)
    if (tiltOf(pts[i][1]) > -4.0f) {
      cfg.calTilt[0] = oT[0], cfg.calTilt[1] = oT[1];
      return sendError("Un angle est visé trop haut : visez-le au sol");
    }

  // Gauche/droite : course normale du servo (1 niveau = 90°). Le zéro est choisi pour que le mur du
  // fond (angle gauche -> angle droit) soit horizontal sur la carte ; le sens, pour que le reste de la
  // pièce soit devant ce mur.
  float sg = oP[1] >= oP[0] ? 1.0f : -1.0f;
  for (int essai = 0; essai < 2; essai++) {
    cfg.calPan[0] = dP - sg;
    cfg.calPan[1] = dP + sg;
    float xl, yl, xr, yr;
    proie::anglesVersSol(panOf(pts[0][0]), tiltOf(pts[0][1]), cfg.height, xl, yl);
    proie::anglesVersSol(panOf(pts[1][0]), tiltOf(pts[1][1]), cfg.height, xr, yr);
    const float phi = atan2f(yr - yl, xr - xl) * 57.29578f;
    const float zero = dP - sg * phi / 90.0f;
    cfg.calPan[0] = zero - sg;
    cfg.calPan[1] = zero + sg;
    float devant = 0;
    proie::anglesVersSol(panOf(pts[0][0]), tiltOf(pts[0][1]), cfg.height, xl, yl);
    for (int i = 2; i < n; i++) {
      float x, y;
      proie::anglesVersSol(panOf(pts[i][0]), tiltOf(pts[i][1]), cfg.height, x, y);
      devant += y - yl;
    }
    if (devant >= 0) break;
    sg = -sg;  // la pièce tombait derrière le mur du fond : le servo tourne dans l'autre sens
  }

  // Endroits de jeu et zones interdites : gardés au même endroit réel (mêmes positions de servo)
  auto pan2 = [&](float a) { return panOf(oP[0] + (a + 90.0f) / 180.0f * (oP[1] - oP[0])); };
  auto tilt2 = [&](float a) { return tiltOf(oT[0] + (a + 90.0f) / 90.0f * (oT[1] - oT[0])); };
  for (int i = 0; i < N_SPOTS; i++) {
    cfg.spots[2 * i] = roundf(pan2(cfg.spots[2 * i]) * 10) / 10;
    cfg.spots[2 * i + 1] = roundf(tilt2(cfg.spots[2 * i + 1]) * 10) / 10;
  }
  for (int i = 0; i < 8; i++) {
    cfg.forb[2 * i] = roundf(pan2(cfg.forb[2 * i]) * 10) / 10;
    cfg.forb[2 * i + 1] = roundf(tilt2(cfg.forb[2 * i + 1]) * 10) / 10;
  }

  cfg.zoneN = n;
  for (int i = 0; i < n; i++) {
    cfg.zone[2 * i] = roundf(panOf(pts[i][0]) * 10) / 10;
    cfg.zone[2 * i + 1] = roundf(tiltOf(pts[i][1]) * 10) / 10;
  }
  configSave();
  sendConfig();
}

// Emplacements de jeu enregistrés : la visée actuelle devient l'emplacement i (1..4), ou on l'efface
static void handleSpot() {
  JsonDocument d;
  if (!body(d)) return;
  int i = constrain((int) (d["i"] | 1), 1, N_SPOTS) - 1;
  String op = d["op"] | "";
  if (op == "set") {
    cfg.spots[2 * i] = roundf(turret.pan() * 10) / 10;
    cfg.spots[2 * i + 1] = min(roundf(turret.tilt() * 10) / 10, -3.0f);
    cfg.spotMask |= (1 << i);
  } else if (op == "clear") {
    cfg.spotMask &= ~(1 << i);
    cfg.spotNames[i][0] = 0;
    if (cfg.where == i + 1) cfg.where = WHERE_ZONE;
  } else if (op == "name") {
    strlcpy(cfg.spotNames[i], d["name"] | "", sizeof cfg.spotNames[i]);
  }
  configSave();
  sendConfig();
}

static void handleZone() {
  JsonDocument d;
  if (!body(d)) return;
  String op = d["op"] | "";
  if (op == "add" && cfg.zoneN < 8) {
    cfg.zone[2 * cfg.zoneN] = roundf(turret.pan() * 10) / 10;
    cfg.zone[2 * cfg.zoneN + 1] = roundf(turret.tilt() * 10) / 10;
    cfg.zoneN++;
  } else if (op == "undo" && cfg.zoneN > 0) {
    cfg.zoneN--;
  } else if (op == "clear") {
    cfg.zoneN = 0;
  } else if (op == "trace") {
    turret.traceZone();
    sendConfig();
    return;
  }
  configSave();
  sendConfig();
}

static void handleForbid() {
  JsonDocument d;
  if (!body(d)) return;
  int i = constrain((int)(d["i"] | 0), 0, 3);
  String op = d["op"] | "";
  if (op == "a") {
    cfg.forb[4 * i] = roundf(turret.pan() * 10) / 10;
    cfg.forb[4 * i + 1] = roundf(turret.tilt() * 10) / 10;
    cfg.forbMask |= (1 << i);
  } else if (op == "b") {
    cfg.forb[4 * i + 2] = roundf(turret.pan() * 10) / 10;
    cfg.forb[4 * i + 3] = roundf(turret.tilt() * 10) / 10;
    cfg.forbMask |= (16 << i);
  } else if (op == "clear") {
    cfg.forbMask &= ~((1 << i) | (16 << i));
  }
  configSave();
  sendConfig();
}

static void handleUpdate() {
  JsonDocument d;
  if (!body(d)) return;
  pendingOta = (d["install"] | false) ? 2 : 1;
  sendOk();
}

static void handleNetwork() {
  JsonDocument d;
  if (!body(d)) return;
  JsonDocument f;
  if (d["host"].is<const char *>()) f["host"] = d["host"];
  if (d["tz"].is<const char *>()) f["tz"] = d["tz"];
  configFromJson(f, false);
  configSave();
  sendOk();
  pendingReboot = true;
}

static void handleWifi() {
  JsonDocument d;
  if (!body(d)) return;
  const char *ssid = d["ssid"] | "";
  if (strlen(ssid) == 0) {
    server.send(400, "application/json", "{\"error\":\"ssid manquant\"}");
    return;
  }
  strlcpy(cfg.wifiSsid, ssid, sizeof cfg.wifiSsid);
  strlcpy(cfg.wifiPass, d["pass"] | "", sizeof cfg.wifiPass);
  if (d["host"].is<const char *>()) strlcpy(cfg.host, sanitizeHost(d["host"]).c_str(), sizeof cfg.host);
  configSave();
  sendOk();
  pendingReboot = true;
}

static void handleScan() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 20; i++) {
    String s = WiFi.SSID(i);
    bool dup = false;
    for (JsonVariant v : a)
      if (s == v.as<const char *>()) dup = true;
    if (!dup && s.length()) a.add(s);
  }
  WiFi.scanDelete();
  sendJson(d);
}

static void handleManifest() {
  server.send(200, "application/manifest+json",
              "{\"name\":\"Tourelle laser\",\"short_name\":\"Tourelle\",\"start_url\":\"/\",\"display\":\"standalone\","
              "\"background_color\":\"#1d1f23\",\"theme_color\":\"#1d1f23\","
              "\"icons\":[{\"src\":\"/icon.png\",\"sizes\":\"192x192\",\"type\":\"image/png\",\"purpose\":\"any maskable\"}]}");
}

void webBegin(bool apMode) {
  ap = apMode;
  if (ap) {
    // Portail captif : toute requête DNS renvoie vers la tourelle
    dns.start(53, "*", WiFi.softAPIP());
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", SETUP_HTML); });
    server.on("/api/scan", HTTP_GET, handleScan);
    server.on("/api/wifi", HTTP_POST, handleWifi);
    server.onNotFound([]() {
      server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/");
      server.send(302, "text/plain", "");
    });
  } else {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", UI_HTML); });
    server.on("/manifest.json", HTTP_GET, handleManifest);
    server.on("/icon.png", HTTP_GET, []() {
      server.sendHeader("Cache-Control", "max-age=86400");
      server.send_P(200, "image/png", (const char *)ICON_PNG, ICON_PNG_LEN);
    });
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/config", HTTP_GET, sendConfig);
    server.on("/api/config", HTTP_POST, handleConfigPost);
    server.on("/api/play", HTTP_POST, handlePlay);
    server.on("/api/stop", HTTP_POST, []() {
      turret.setCalib(false);
      turret.stop();
      sendOk();
    });
    server.on("/api/aim", HTTP_POST, handleAim);
    server.on("/api/surface", HTTP_POST, handleSurface);
    server.on("/api/laser", HTTP_POST, handleLaser);
    server.on("/api/calib", HTTP_POST, handleCalib);
    server.on("/api/raw", HTTP_POST, handleRaw);
    server.on("/api/room", HTTP_POST, handleRoom);
    server.on("/api/zone", HTTP_POST, handleZone);
    server.on("/api/spot", HTTP_POST, handleSpot);
    server.on("/api/forbid", HTTP_POST, handleForbid);
    server.on("/api/update", HTTP_POST, handleUpdate);
    server.on("/api/network", HTTP_POST, handleNetwork);
    server.on("/api/wifi", HTTP_POST, handleWifi);
    // Réinitialisation d'usine : efface tous les réglages, Wi-Fi compris
    server.on("/api/factory", HTTP_POST, []() {
      turret.setCalib(false);
      turret.stop();
      LittleFS.remove("/config.json");
      LittleFS.remove("/config.tmp");
      sendOk();
      pendingReboot = true;
    });
    server.on("/api/reboot", HTTP_POST, []() {
      sendOk();
      pendingReboot = true;
    });
    server.onNotFound([]() { server.send(404, "text/plain", "Introuvable"); });
  }
  server.begin();
}

void webLoop() {
  if (ap) dns.processNextRequest();
  server.handleClient();
}
