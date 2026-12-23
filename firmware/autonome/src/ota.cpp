#include "ota.h"
#include "config.h"
#include "turret.h"
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>

String otaLatest;
String otaStatus = "Jamais vérifié";

// Autorités de certification embarquées par le cœur Arduino-ESP32 :
// la connexion à GitHub est vérifiée, un firmware ne peut pas être substitué en route.
extern const uint8_t x509_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t x509_crt_bundle_end[] asm("_binary_x509_crt_bundle_end");

static String baseUrl() { return String("https://github.com/") + OTA_REPO + "/releases/latest/download/"; }

int versionCompare(const String &a, const String &b) {
  int ia = 0, ib = 0;
  for (int part = 0; part < 4; part++) {
    long va = 0, vb = 0;
    while (ia < (int)a.length() && isDigit(a[ia])) va = va * 10 + (a[ia++] - '0');
    while (ib < (int)b.length() && isDigit(b[ib])) vb = vb * 10 + (b[ib++] - '0');
    if (va != vb) return va > vb ? 1 : -1;
    if (ia < (int)a.length() && a[ia] == '.') ia++;
    if (ib < (int)b.length() && b[ib] == '.') ib++;
  }
  return 0;
}

bool otaCheck() {
  if (strlen(OTA_REPO) == 0) {
    otaStatus = "Dépôt GitHub non configuré";
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    otaStatus = "Pas de connexion Wi-Fi";
    return false;
  }
  NetworkClientSecure client;
  client.setCACertBundle(x509_crt_bundle_start, x509_crt_bundle_end - x509_crt_bundle_start);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  if (!http.begin(client, baseUrl() + "version.txt")) {
    otaStatus = "Connexion à GitHub impossible";
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    otaStatus = code == 404 ? String("Aucune version publiée") : "Erreur GitHub " + String(code);
    http.end();
    return false;
  }
  String v = http.getString();
  http.end();
  v.trim();
  if (v.startsWith("v")) v.remove(0, 1);
  if (v.length() == 0 || v.length() > 20 || !isDigit(v[0])) {
    otaStatus = "Réponse de GitHub illisible";
    return false;
  }
  otaLatest = v;
  bool newer = versionCompare(v, FW_VERSION) > 0;
  otaStatus = newer ? "Version " + v + " disponible" : String("À jour");
  return newer;
}

void otaUpdate(bool force) {
  bool newer = otaCheck();
  if (otaLatest.length() == 0) return;
  if (!newer && !force) return;
  // Tout arrêter avant de télécharger : le téléchargement bloque la boucle principale
  turret.setCalib(false);
  turret.stop();
  turret.tick();
  otaStatus = "Installation de la version " + otaLatest + "…";
  Serial.println(otaStatus);

  NetworkClientSecure client;
  client.setCACertBundle(x509_crt_bundle_start, x509_crt_bundle_end - x509_crt_bundle_start);
  client.setTimeout(20);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(client, baseUrl() + "firmware.bin");
  // On n'arrive ici qu'en cas d'échec (sinon l'ESP a redémarré)
  if (r == HTTP_UPDATE_FAILED) otaStatus = "Échec : " + httpUpdate.getLastErrorString();
  else otaStatus = "Aucune mise à jour installée";
  Serial.println(otaStatus);
}
