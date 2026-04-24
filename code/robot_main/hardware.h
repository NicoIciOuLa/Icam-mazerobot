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
//  À appeler dans setup(). Configure I2C, PCF8574, pins ESP8266, interruptions.
void hw_init();

// ----------------------------------------------------------------------------
//  Capteurs de distance HC-SR04
// ----------------------------------------------------------------------------
//  Retourne la distance en cm. 0 = hors plage (pas d'écho reçu).
long hw_read_distance_gauche();
long hw_read_distance_avant();
long hw_read_distance_droit();

// ----------------------------------------------------------------------------
//  Capteur IR ligne d'arrivée (LM393 via PCF8574 U19 P7)
// ----------------------------------------------------------------------------
//  True si bande réfléchissante détectée.
bool hw_read_finish_line();

// ----------------------------------------------------------------------------
//  Encodeurs Hall des moteurs FIT0450
// ----------------------------------------------------------------------------
//  Retourne le nombre de ticks cumulés depuis le dernier reset.
//  Un seul fil par moteur (pas de quadrature) : comptage sans info de sens.
//  La couche mouvements sait dans quel sens elle a commandé le moteur.
long hw_get_ticks_gauche();
long hw_get_ticks_droit();

//  Remet à zéro les compteurs.
void hw_reset_ticks();

// ----------------------------------------------------------------------------
//  Moteurs
// ----------------------------------------------------------------------------
//  Pilotage combiné direction (PCF8574) + vitesse (PWM direct ESP).
//  vitesse : -1023..+1023 (signe = sens)
void hw_set_moteur_gauche(int vitesse);
void hw_set_moteur_droit(int vitesse);

//  Arrêt immédiat des deux moteurs
void hw_stop_moteurs();

#endif // HARDWARE_H
