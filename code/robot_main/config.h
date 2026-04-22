// ============================================================================
//  config.h — Configuration matérielle et constantes du robot
// ============================================================================
//  Un seul endroit pour modifier les pins, seuils et vitesses.
//  Tous les autres fichiers incluent ce header.
// ============================================================================

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Adresses I2C des expanseurs PCF8574
// ----------------------------------------------------------------------------
#define PCF_MOTEURS_ADDR   0x20   // Contrôle direction moteurs (INPUT1..INPUT4)
#define PCF_TRIG_ADDR      0x21   // Pins TRIG des capteurs ultrasons

// ----------------------------------------------------------------------------
//  Pins ESP8266
// ----------------------------------------------------------------------------
// Bus I2C
#define PIN_I2C_SDA        D2
#define PIN_I2C_SCL        D1

// PWM vitesse moteurs (directement sur ESP8266)
#define PIN_MOTEUR_GAUCHE_SPEED   D5   // ENA du L298N
#define PIN_MOTEUR_DROIT_SPEED    D6   // ENB du L298N

// ECHO des capteurs HC-SR04 (via level shifter 5V -> 3.3V)
#define PIN_ECHO_GAUCHE    D3
#define PIN_ECHO_AVANT     D4
#define PIN_ECHO_DROIT     D7

// Capteur IR ligne d'arrivée
#define PIN_IR_FINISH      D8         // À VÉRIFIER / AJUSTER

// ----------------------------------------------------------------------------
//  Pins PCF8574 — moteurs (direction)
// ----------------------------------------------------------------------------
#define PCF_MOT_GAUCHE_IN1   P0
#define PCF_MOT_GAUCHE_IN2   P1
#define PCF_MOT_DROIT_IN3    P2
#define PCF_MOT_DROIT_IN4    P3

// ----------------------------------------------------------------------------
//  Pins PCF8574 — TRIG des HC-SR04
// ----------------------------------------------------------------------------
#define PCF_TRIG_GAUCHE    P0
#define PCF_TRIG_AVANT     P1
#define PCF_TRIG_DROIT     P2

// ----------------------------------------------------------------------------
//  Paramètres de navigation
// ----------------------------------------------------------------------------
#define TAILLE_CASE_CM         20    // Taille d'une case du labyrinthe
#define SEUIL_MUR_CM           15    // En dessous = mur détecté
#define MARGE_CENTRAGE_CM       2    // Tolérance de centrage entre murs

// ----------------------------------------------------------------------------
//  Paramètres moteurs
// ----------------------------------------------------------------------------
#define VITESSE_CROISIERE     800    // PWM 0..1023 (ESP8266 = 10 bits)
#define VITESSE_VIRAGE        500    // PWM pour rotation sur place
#define VITESSE_CORRECTION    300    // PWM pour correction légère

// ----------------------------------------------------------------------------
//  Timing
// ----------------------------------------------------------------------------
#define PULSEIN_TIMEOUT_US    7000   // Timeout pulseIn() HC-SR04 (~1m max)
#define LOOP_DELAY_MS           30   // Délai entre deux cycles de boucle

// ----------------------------------------------------------------------------
//  Algorithme — durées max
// ----------------------------------------------------------------------------
#define ALGO_TIMEOUT_MS     600000   // 10 minutes par algo

#endif // CONFIG_H