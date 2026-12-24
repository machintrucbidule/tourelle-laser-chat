// Tourelle laser pour chat - firmware autonome (sans Home Assistant)
// ESP32-C6 Super Mini, 2 servos (pan/tilt), laser 650 nm.
//
// - premier démarrage : point d'accès Wi-Fi "Tourelle-Laser" pour choisir le réseau
// - ensuite : interface web sur http://<nom-d-hote>.local
// - programmes horaires, zones de jeu et zones interdites, calibration
// - mises à jour automatiques depuis les releases GitHub du dépôt

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <time.h>
#include <esp_system.h>

#include "config.h"
#include "ota.h"
#include "turret.h"
#include "web.h"

static bool apMode = false;
static uint32_t apSince = 0;
static int lastMinute = -1;
static bool wantOta = false, bootOtaDone = false;

struct PendingStart {
  bool active = false;
  uint32_t due = 0;
  int pattern = 0, intensity = 50, duration = 120;
  float size = 0;
  int where = 0;
} pend;

static bool isDevBuild() { return strstr(FW_VERSION, "dev") != nullptr; }

static void wifiStart() {
  WiFi.persistent(false);
  // Le nom d'hôte doit être posé avant de démarrer le Wi-Fi pour être annoncé au routeur (DHCP)
  WiFi.setHostname(cfg.host);
  if (cfg.wifiSsid[0]) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
    // Les servos partagent le 5 V de l'USB, sans condensateur : la radio reste éveillée, pour un courant
    // régulier qui ne les fait pas tressaillir. La puissance d'émission reste au maximum (réduite à
    // 8,5 dBm, la tourelle n'était plus joignable).
    WiFi.setSleep(false);
    Serial.printf("Connexion au Wi-Fi \"%s\"", cfg.wifiSsid);
    uint32_t t0 = millis();
    // La tête continue de bouger (animation de démarrage) pendant qu'on attend le Wi-Fi
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
      turret.tick();
      delay(10);
    }
    Serial.println();
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Connecté : http://%s.local  (%s)\n", cfg.host, WiFi.localIP().toString().c_str());
    // Même nom en mDNS : http://<nom>.local
    if (MDNS.begin(cfg.host)) MDNS.addService("http", "tcp", 80);
    configTzTime(cfg.tz, "pool.ntp.org", "time.google.com");
  } else {
    apMode = true;
    apSince = millis();
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Tourelle-Laser");
    Serial.printf("Point d'accès \"Tourelle-Laser\" : http://%s\n", WiFi.softAPIP().toString().c_str());
  }
}

static void scheduler() {
  time_t now = time(nullptr);
  if (now < 1700000000) return;  // heure pas encore synchronisée
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_min != lastMinute) {
    lastMinute = t.tm_min;
    const int wd = (t.tm_wday + 6) % 7;  // 0 = lundi
    for (int i = 0; i < cfg.nSched; i++) {
      const Schedule &s = cfg.sched[i];
      if (s.on && ((s.days >> wd) & 1) && s.hour == t.tm_hour && s.minute == t.tm_min) {
        pend.active = true;
        pend.due = millis() + (s.jitter ? (uint32_t)random(0, (long)s.jitter * 60000L + 1) : 0);
        pend.pattern = s.pattern;
        pend.intensity = s.intensity;
        pend.duration = s.duration;
        pend.size = s.size;
        pend.where = s.where;
      }
    }
    // Mise à jour automatique chaque nuit
    if (t.tm_hour == 4 && t.tm_min == 7) wantOta = true;
  }
  if (pend.active && (int32_t)(millis() - pend.due) >= 0) {
    pend.active = false;
    // On ne coupe pas une session, une calibration ou un tracé en cours
    if (!turret.busy()) turret.startPlay(pend.pattern, pend.intensity, pend.duration, pend.size, pend.where);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.printf("\nTourelle laser - firmware autonome %s\n", FW_VERSION);
  turret.begin();
  if (!configLoad()) Serial.println("Pas de configuration enregistrée : valeurs par défaut");
  turret.stop();  // laser éteint, tête au repos
  // Animation seulement au branchement, pas après un redémarrage tout seul (mise à jour de nuit...)
  const bool branchement = esp_reset_reason() == ESP_RST_POWERON;
  if (branchement) turret.bootAnim();
  wifiStart();
  // Connectée au Wi-Fi de la maison : gauche-droite. Sinon (réseau de configuration) : retour au repos.
  turret.wifiResult(!apMode);
  webBegin(apMode);
}

void loop() {
  turret.tick();
  webLoop();

  if (pendingReboot) {
    turret.setCalib(false);
    turret.stop();
    turret.tick();
    delay(800);  // laisse partir la réponse HTTP
    ESP.restart();
  }

  if (apMode) {
    // Réseau connu mais absent au démarrage (box qui redémarre...) : on réessaie toutes les 5 min
    if (cfg.wifiSsid[0] && millis() - apSince > 300000 && WiFi.softAPgetStationNum() == 0) ESP.restart();
    return;
  }

  if (pendingOta) {
    int mode = pendingOta;
    pendingOta = 0;
    if (mode == 2) otaUpdate(true);
    else otaCheck();
  }

  static uint32_t lastSched = 0;
  if (millis() - lastSched >= 1000) {
    lastSched = millis();
    scheduler();
    // Une vérification peu après le démarrage, puis chaque nuit
    if (!bootOtaDone && millis() > 120000 && WiFi.status() == WL_CONNECTED) {
      bootOtaDone = true;
      wantOta = true;
    }
    if (wantOta && !turret.busy() && WiFi.status() == WL_CONNECTED) {
      wantOta = false;
      if (isDevBuild()) otaCheck();  // une version de développement ne s'écrase pas toute seule
      else otaUpdate(false);
    }
  }
}
