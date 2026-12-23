// Mises à jour à distance depuis les "releases" GitHub du dépôt OTA_REPO
#pragma once
#include <Arduino.h>

extern String otaLatest;  // dernière version publiée connue ("" = pas encore vérifié)
extern String otaStatus;  // message lisible pour l'interface

// Interroge GitHub. Vrai si une version plus récente que FW_VERSION existe.
bool otaCheck();
// Vérifie puis installe si nécessaire (redémarre en cas de succès).
// force : réinstalle la dernière version même si elle est déjà en place.
void otaUpdate(bool force);
// Compare deux versions "1.2.3" : >0 si a est plus récente que b
int versionCompare(const String &a, const String &b);
