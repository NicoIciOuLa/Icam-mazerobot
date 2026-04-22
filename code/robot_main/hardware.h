// ============================================================================
//  hardware.h — Couche 1 : accès bas niveau au matériel
// ============================================================================
//  Fonctions d'abstraction du hardware.
//  Les couches supérieures (mouvements, navigation) ne parlent qu'à celle-ci.
// ============================================================================

#ifndef HARDWARE_H
#define HARDWARE_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Initialisation
// ----------------------------------------------------------------------------
// À appeler dans setup(). Configure I2C, PCF8574, pins ESP8266.
void hw_init();

// ----------------------------------------------------------------------------
//  Capteurs de distance (HC-SR04 via PCF8574 pour TRIG + ECHO sur ESP)
// ----------------------------------------------------------------------------
// Retourne la distance en cm. 0 = hors plage (pas d'écho reçu).
long hw_read_distance_gauche();
long hw_read_distance_avant();
long hw_read_distance_droit();

// ----------------------------------------------------------------------------
//  Capteur IR ligne d'arrivée
// ----------------------------------------------------------------------------
// True si bande réfléchissante détectée.
bool hw_read_finish_line();

// ----------------------------------------------------------------------------
//  Moteurs
// ----------------------------------------------------------------------------
// Direction de chaque moteur.
// Valeur PWM 0..1023 pour la vitesse. Signe = sens.
//   vitesse > 0 : avant
//   vitesse = 0 : arrêt
//   vitesse < 0 : arrière
void hw_set_moteur_gauche(int vitesse);
void hw_set_moteur_droit(int vitesse);

// Arrêt immédiat des deux moteurs
void hw_stop_moteurs();

#endif // HARDWARE_H