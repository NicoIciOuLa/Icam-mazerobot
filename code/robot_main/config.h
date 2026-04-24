// ============================================================================
//  config.h — Configuration matérielle et constantes du robot Icam'aze
// ============================================================================
//  Source de vérité : Schema_Elec_V3 (Evan, avril 2026)
//  Un seul endroit pour modifier les pins, seuils et vitesses.
//  Tous les autres fichiers incluent ce header.
// ============================================================================

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Adresses I2C des expanseurs PCF8574
// ----------------------------------------------------------------------------
//  U19 : A0=GND, A1=GND, A2=3V3  -> 0x20 + 0b100 = 0x24
//  U25 : A0=3V3, A1=GND, A2=3V3  -> 0x20 + 0b101 = 0x25
// ----------------------------------------------------------------------------
#define PCF_MOTEURS_ADDR   0x24   // U19 : contrôle L298N + IR finish line
#define PCF_TRIG_ADDR      0x25   // U25 : TRIG des 3 HC-SR04

// ----------------------------------------------------------------------------
//  Pins ESP8266 — bus I2C
// ----------------------------------------------------------------------------
#define PIN_I2C_SDA        D2
#define PIN_I2C_SCL        D1

// ----------------------------------------------------------------------------
//  Pins ESP8266 — PWM vitesse moteurs (directement sur ESP, pas via PCF)
// ----------------------------------------------------------------------------
#define PIN_MOTEUR_GAUCHE_SPEED   D5   // ENABLEA du L298N
#define PIN_MOTEUR_DROIT_SPEED    D6   // ENABLEB du L298N

// ----------------------------------------------------------------------------
//  Pins ESP8266 — ECHO des HC-SR04 (via level shifter TXB0108 5V->3.3V)
// ----------------------------------------------------------------------------
#define PIN_ECHO_GAUCHE    D3
#define PIN_ECHO_AVANT     D4
#define PIN_ECHO_DROIT     D7

// ----------------------------------------------------------------------------
//  Pins ESP8266 — Encodeurs Hall des moteurs FIT0450
// ----------------------------------------------------------------------------
//  ATTENTION : câblés sur RX (GPIO3) et TX (GPIO1) via switches physiques.
//  Les switches DOIVENT être OFF pendant le flashage/upload du code,
//  puis remis ON pour les tests avec encodeurs.
//  Pendant que les switches sont ON : AUCUN Serial.println possible.
// ----------------------------------------------------------------------------
#define PIN_ENCODER_GAUCHE    3      // RX / GPIO3
#define PIN_ENCODER_DROIT     1      // TX / GPIO1

// ----------------------------------------------------------------------------
//  Pins PCF8574 U19 (moteurs + IR finish)
// ----------------------------------------------------------------------------
#define PCF_MOT_GAUCHE_IN1   P0      // INPUT1 du L298N
#define PCF_MOT_GAUCHE_IN2   P1      // INPUT2 du L298N
#define PCF_MOT_DROIT_IN3    P2      // INPUT3 du L298N
#define PCF_MOT_DROIT_IN4    P3      // INPUT4 du L298N
#define PCF_IR_FINISH        P7      // Sortie LM393 (IR ligne d'arrivée)

// ----------------------------------------------------------------------------
//  Pins PCF8574 U25 (TRIG des HC-SR04)
// ----------------------------------------------------------------------------
#define PCF_TRIG_GAUCHE    P0
#define PCF_TRIG_AVANT     P1
#define PCF_TRIG_DROIT     P2

// ----------------------------------------------------------------------------
//  Paramètres physiques du robot
// ----------------------------------------------------------------------------
#define DIAMETRE_ROUE_MM        80     // Roues WH80 silicone
#define TICKS_PAR_TOUR          971    // FIT0450 encodeur Hall (1 voie = 971-972 ticks)
#define TAILLE_CASE_CM          20     // Taille d'une case du labyrinthe

// Distance parcourue par tick (mm)
//   circonférence = pi * D = pi * 80 ≈ 251.3 mm
//   distance / tick = 251.3 / 971 ≈ 0.259 mm
#define MM_PAR_TICK_x1000     259      // mm * 1000 (travailler en entier)

// Ticks pour 20 cm = 200 mm :
//   nb_ticks = 200 / 0.259 ≈ 772
#define TICKS_PAR_CASE          772

// Ticks pour 90° (rotation sur place, moteurs opposés) :
//   Distance parcourue par chaque roue = (pi * entraxe) / 4
//   ENTRAXE_MM = distance entre les deux roues (A MESURER SUR LE ROBOT REEL)
//   TICKS_PAR_90 à calibrer empiriquement, valeur de départ approximative
#define ENTRAXE_MM              110    // À AJUSTER : mesurer précisément
#define TICKS_PAR_90            335    // (pi * 110 / 4) / 0.259 ≈ 334 — à caler

// ----------------------------------------------------------------------------
//  Navigation / seuils de détection
// ----------------------------------------------------------------------------
#define SEUIL_MUR_CM           15      // En dessous = mur détecté
#define MARGE_CENTRAGE_CM       2      // Tolérance de centrage entre murs

// ----------------------------------------------------------------------------
//  Paramètres moteurs (PWM ESP8266 = 10 bits = 0..1023)
// ----------------------------------------------------------------------------
#define VITESSE_CROISIERE     800      // Vitesse normale en ligne droite
#define VITESSE_VIRAGE        500      // Vitesse pour rotation sur place
#define VITESSE_CORRECTION    300      // Vitesse pour correction légère

// ----------------------------------------------------------------------------
//  Timing
// ----------------------------------------------------------------------------
#define PULSEIN_TIMEOUT_US    7000     // Timeout pulseIn() HC-SR04 (~1m max)
#define LOOP_DELAY_MS           30     // Délai entre deux cycles de boucle
#define TIMEOUT_MOUVEMENT_MS  5000     // Timeout sécurité par primitive

// ----------------------------------------------------------------------------
//  Algorithme — durée max
// ----------------------------------------------------------------------------
#define ALGO_TIMEOUT_MS     600000     // 10 minutes par algo (cf. spec projet)

#endif // CONFIG_H
