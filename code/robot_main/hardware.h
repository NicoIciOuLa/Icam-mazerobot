// ============================================================================
//  hardware.h — Couche 1 : acces bas niveau au materiel
// ============================================================================
//  Fonctions d'abstraction du hardware.
//  Les couches superieures (mouvements, navigation) ne parlent qu'a celle-ci.
// ============================================================================

#ifndef HARDWARE_H
#define HARDWARE_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Initialisation
// ----------------------------------------------------------------------------
//  A appeler dans setup(). Configure I2C, PCF8574, pins ESP8266, interruptions.
void hw_init();

// ----------------------------------------------------------------------------
//  Capteurs de distance HC-SR04
// ----------------------------------------------------------------------------
//  Retourne la distance en cm. 0 = hors plage (pas d'echo recu).
long hw_read_distance_gauche();
long hw_read_distance_avant();
long hw_read_distance_droit();

// ----------------------------------------------------------------------------
//  Capteur IR ligne d'arrivee (LM393 via PCF8574 U19 P7)
// ----------------------------------------------------------------------------
//  True si bande reflechissante detectee.
bool hw_read_finish_line();

// ----------------------------------------------------------------------------
//  Encodeurs Hall des moteurs FIT0450
// ----------------------------------------------------------------------------
//  Retourne le nombre de ticks cumules depuis le dernier reset.
//  Un seul fil par moteur (pas de quadrature) : comptage sans info de sens.
//  La couche mouvements sait dans quel sens elle a commande le moteur.
long hw_get_ticks_gauche();
long hw_get_ticks_droit();

//  Remet a zero les compteurs.
void hw_reset_ticks();

// ----------------------------------------------------------------------------
//  Moteurs
// ----------------------------------------------------------------------------
//  Pilotage combine direction (PCF8574) + vitesse (PWM direct ESP).
//  vitesse : -1023..+1023 (signe = sens)
void hw_set_moteur_gauche(int vitesse);
void hw_set_moteur_droit(int vitesse);

//  Arret immediat des deux moteurs
void hw_stop_moteurs();

// ----------------------------------------------------------------------------
//  Boutons poussoirs (S2, S3, S4 via PCF8574 U19)
// ----------------------------------------------------------------------------
//  Retourne true si le bouton est actuellement presse (etat instantane).
//  Pour detecter un appui "front montant", preferer hw_wait_button_pressed().
bool hw_read_button_S2();   // Right-hand
bool hw_read_button_S3();   // DFS
bool hw_read_button_S4();   // Dijkstra

//  Attend qu'un bouton soit presse (bloquant, avec anti-rebond).
//  Retourne 2, 3 ou 4 selon le bouton qui a ete presse.
int hw_wait_any_button();

// ----------------------------------------------------------------------------
//  LEDs de statut (LE1..LE5 via PCF8574 U25)
// ----------------------------------------------------------------------------
void hw_led_ready(bool on);        // LE1 : alim / robot pret
void hw_led_righthand(bool on);    // LE2 : right-hand actif
void hw_led_dfs(bool on);          // LE3 : DFS actif
void hw_led_dijkstra(bool on);     // LE4 : Dijkstra actif
void hw_led_finish(bool on);       // LE5 : ligne d'arrivee atteinte

//  Eteint toutes les LEDs d'algo (LE2/LE3/LE4), laisse LE1 et LE5 telles quelles.
void hw_led_all_algos_off();

#endif // HARDWARE_H
