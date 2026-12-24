#include "config.h"
#include <LittleFS.h>

Config cfg;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

String sanitizeHost(const char *in) {
  String out;
  for (const char *p = in; *p && out.length() < 32; p++) {
    char c = *p;
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += c;
    else if ((c == '-' || c == ' ' || c == '_') && out.length() > 0 && !out.endsWith("-")) out += '-';
  }
  while (out.endsWith("-")) out.remove(out.length() - 1);
  if (out.length() == 0) out = "tourelle-laser";
  return out;
}

void configFromJson(JsonVariantConst d, bool withWifi) {
  if (withWifi) {
    if (d["wifiSsid"].is<const char *>()) strlcpy(cfg.wifiSsid, d["wifiSsid"], sizeof cfg.wifiSsid);
    if (d["wifiPass"].is<const char *>()) strlcpy(cfg.wifiPass, d["wifiPass"], sizeof cfg.wifiPass);
  }
  if (d["host"].is<const char *>()) strlcpy(cfg.host, sanitizeHost(d["host"]).c_str(), sizeof cfg.host);
  if (d["tz"].is<const char *>() && strlen(d["tz"]) > 0) strlcpy(cfg.tz, d["tz"], sizeof cfg.tz);

  if (d["calPan"].is<JsonArrayConst>() && d["calPan"].size() == 2) {
    const float a = d["calPan"][0], b = d["calPan"][1];
    if (calPanOk(a, b)) cfg.calPan[0] = a, cfg.calPan[1] = b;
  } else if (!d["gainPan"].isNull()) {
    // Réglages d'avant la 1.6.0 (décalage, course, inversion) : convertis une fois en repères
    const float g = (d["invPan"] | false ? -1.0f : 1.0f) * clampf(d["gainPan"], 70, 130) / 100.0f, tr = d["trimPan"] | 0.0f;
    cfg.calPan[0] = g * (-90.0f + tr) / 90.0f;
    cfg.calPan[1] = g * (90.0f + tr) / 90.0f;
  }
  if (d["calTilt"].is<JsonArrayConst>() && d["calTilt"].size() == 2) {
    const float a = d["calTilt"][0], b = d["calTilt"][1];
    if (calTiltOk(a, b)) cfg.calTilt[0] = a, cfg.calTilt[1] = b;
  } else if (!d["gainTilt"].isNull()) {
    const float g = (d["invTilt"] | false ? -1.0f : 1.0f) * clampf(d["gainTilt"], 70, 130) / 100.0f, tr = d["trimTilt"] | 0.0f;
    cfg.calTilt[0] = g * (-90.0f - TILT_ZERO + tr) / 90.0f;
    cfg.calTilt[1] = g * (0.0f - TILT_ZERO + tr) / 90.0f;
  }

  if (d["rect"].is<JsonArrayConst>() && d["rect"].size() == 4) {
    cfg.rect[0] = clampf(d["rect"][0], MECH_PAN_MIN, MECH_PAN_MAX);
    cfg.rect[1] = clampf(d["rect"][1], MECH_PAN_MIN, MECH_PAN_MAX);
    cfg.rect[2] = clampf(d["rect"][2], MECH_TILT_MIN, MECH_TILT_MAX);
    cfg.rect[3] = clampf(d["rect"][3], MECH_TILT_MIN, MECH_TILT_MAX);
  }
  if (d["zone"].is<JsonArrayConst>()) {
    JsonArrayConst a = d["zone"];
    cfg.zoneN = clampi(a.size() / 2, 0, 8);
    for (int i = 0; i < cfg.zoneN * 2; i++) cfg.zone[i] = a[i];
  }
  if (d["forb"].is<JsonArrayConst>() && d["forb"].size() == 16) {
    for (int i = 0; i < 16; i++) cfg.forb[i] = d["forb"][i];
  }
  if (!d["forbMask"].isNull()) cfg.forbMask = d["forbMask"];

  if (!d["playSize"].isNull()) cfg.playSize = clampf(d["playSize"], 0.3f, 6.0f);
  if (!d["height"].isNull()) cfg.height = clampf(d["height"], 0.3f, 4.0f);
  if (!d["where"].isNull()) cfg.where = clampi(d["where"], WHERE_RANDOM, WHERE_AIM);
  if (!d["spotMask"].isNull()) cfg.spotMask = (uint8_t) (d["spotMask"] | 0) & 0x0F;
  if (d["spots"].is<JsonArrayConst>() && d["spots"].size() == 2 * N_SPOTS) {
    for (int i = 0; i < 2 * N_SPOTS; i++) cfg.spots[i] = d["spots"][i];
  }
  if (d["spotNames"].is<JsonArrayConst>() && d["spotNames"].size() == N_SPOTS) {
    for (int i = 0; i < N_SPOTS; i++) strlcpy(cfg.spotNames[i], d["spotNames"][i] | "", sizeof cfg.spotNames[i]);
  }
  if (!d["pattern"].isNull()) cfg.pattern = clampi(d["pattern"], 0, N_PATTERNS - 1);
  if (!d["intensity"].isNull()) cfg.intensity = clampi(d["intensity"], 10, 100);
  if (!d["duration"].isNull()) cfg.duration = clampi(d["duration"], 10, 900);
  if (!d["laserPower"].isNull()) cfg.laserPower = clampi(d["laserPower"], 5, 100);
  if (!d["setupDone"].isNull()) cfg.setupDone = d["setupDone"];
  if (!d["laserTimeout"].isNull()) cfg.laserTimeout = clampi(d["laserTimeout"], 0, 30);

  if (d["sched"].is<JsonArrayConst>()) {
    JsonArrayConst a = d["sched"];
    cfg.nSched = 0;
    for (JsonObjectConst o : a) {
      if (cfg.nSched >= MAX_SCHED) break;
      Schedule &s = cfg.sched[cfg.nSched++];
      s.on = o["on"] | true;
      s.days = (uint8_t)(o["days"] | 0x7F) & 0x7F;
      s.hour = clampi(o["hour"] | 18, 0, 23);
      s.minute = clampi(o["minute"] | 0, 0, 59);
      s.pattern = clampi(o["pattern"] | PATTERN_RANDOM, PATTERN_RANDOM, N_PATTERNS - 1);
      s.intensity = clampi(o["intensity"] | 50, 10, 100);
      s.duration = clampi(o["duration"] | 120, 10, 900);
      s.jitter = clampi(o["jitter"] | 0, 0, 120);
      s.size = clampf(o["size"] | 0.0f, 0.0f, 6.0f);
      s.where = clampi(o["where"] | WHERE_ZONE, WHERE_RANDOM, N_SPOTS);
    }
  }
}

void configToJson(JsonDocument &d) {
  d["wifiSsid"] = cfg.wifiSsid;
  d["host"] = cfg.host;
  d["tz"] = cfg.tz;
  JsonArray cp = d["calPan"].to<JsonArray>(), ct = d["calTilt"].to<JsonArray>();
  for (int i = 0; i < 2; i++) cp.add(cfg.calPan[i]), ct.add(cfg.calTilt[i]);
  JsonArray r = d["rect"].to<JsonArray>();
  for (int i = 0; i < 4; i++) r.add(cfg.rect[i]);
  JsonArray z = d["zone"].to<JsonArray>();
  for (int i = 0; i < cfg.zoneN * 2; i++) z.add(cfg.zone[i]);
  JsonArray f = d["forb"].to<JsonArray>();
  for (int i = 0; i < 16; i++) f.add(cfg.forb[i]);
  d["forbMask"] = cfg.forbMask;
  d["playSize"] = cfg.playSize;
  d["height"] = cfg.height;
  d["where"] = cfg.where;
  d["spotMask"] = cfg.spotMask;
  JsonArray sp = d["spots"].to<JsonArray>();
  for (int i = 0; i < 2 * N_SPOTS; i++) sp.add(cfg.spots[i]);
  JsonArray sn = d["spotNames"].to<JsonArray>();
  for (int i = 0; i < N_SPOTS; i++) sn.add(cfg.spotNames[i]);
  d["pattern"] = cfg.pattern;
  d["intensity"] = cfg.intensity;
  d["duration"] = cfg.duration;
  d["laserPower"] = cfg.laserPower;
  d["laserTimeout"] = cfg.laserTimeout;
  d["setupDone"] = cfg.setupDone;
  JsonArray s = d["sched"].to<JsonArray>();
  for (int i = 0; i < cfg.nSched; i++) {
    JsonObject o = s.add<JsonObject>();
    const Schedule &c = cfg.sched[i];
    o["on"] = c.on;
    o["days"] = c.days;
    o["hour"] = c.hour;
    o["minute"] = c.minute;
    o["pattern"] = c.pattern;
    o["intensity"] = c.intensity;
    o["duration"] = c.duration;
    o["jitter"] = c.jitter;
    o["size"] = c.size;
    o["where"] = c.where;
  }
}

bool configLoad() {
  if (!LittleFS.begin(true)) return false;
  File f = LittleFS.open("/config.json", "r");
  if (!f) return false;
  JsonDocument d;
  DeserializationError e = deserializeJson(d, f);
  f.close();
  if (e) return false;
  configFromJson(d, true);
  return true;
}

bool configSave() {
  JsonDocument d;
  configToJson(d);
  d["wifiPass"] = cfg.wifiPass;
  // Écriture dans un fichier temporaire puis renommage : pas de config tronquée si coupure
  File f = LittleFS.open("/config.tmp", "w");
  if (!f) return false;
  size_t n = serializeJson(d, f);
  f.close();
  if (n == 0) return false;
  LittleFS.remove("/config.json");
  return LittleFS.rename("/config.tmp", "/config.json");
}
