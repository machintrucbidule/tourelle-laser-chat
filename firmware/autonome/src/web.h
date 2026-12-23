// Serveur web : interface et API JSON
#pragma once
#include <Arduino.h>

void webBegin(bool apMode);
void webLoop();

// Actions différées, exécutées par la boucle principale après la réponse HTTP
extern bool pendingReboot;
extern int pendingOta;  // 0 = rien, 1 = vérifier, 2 = installer (forcé)
