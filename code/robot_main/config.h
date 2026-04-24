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
//  U19 : A0=GND, A1=GND, A2=3V3            -> 0x20 + 0b100 = 0x24
//        Moteurs (INPUT1..4) + IR finish + 3 boutons S2/S3/S4
//  U25 : A0=3V3, A1=GND, A2=3V3            -> 0x20 + 0b101 = 0x25
//        TRIG des 3 HC-SR04 + 5 LEDs de statut
// ----------------------------------------------------------------------------
#define PCF_U19_ADDR       0x24
#define PCF_U25_ADDR       0x25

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
//  Cables sur RX (GPIO3) et TX (GPIO1) via switches physiques.
//  Les switches DOIVENT etre OFF pendant le flashage/upload du code,
//  puis remis ON pour les tests avec encodeurs.
//  Pendant que les switches sont ON : AUCUN Serial.println possible.
// ----------------------------------------------------------------------------
#define PIN_ENCODER_GAUCHE    3      // RX / GPIO3
#define PIN_ENCODER_DROIT     1      // TX / GPIO1

// ----------------------------------------------------------------------------
//  Pins PCF8574 U19 (moteurs + IR + boutons)
// ----------------------------------------------------------------------------
// Moteurs L298N (direction)
#define PCF_MOT_GAUCHE_IN1   P0      // INPUT1 du L298N
#define PCF_MOT_GAUCHE_IN2   P1      // INPUT2 du L298N
#define PCF_MOT_DROIT_IN3    P2      // INPUT3 du L298N
#define PCF_MOT_DROIT_IN4    P3      // INPUT4 du L298N

// Boutons poussoirs (pull-down : HIGH = presse, LOW = relache)
#define PCF_BOUTON_S2        P4      // S2 -> lance RIGHT-HAND
#define PCF_BOUTON_S3        P5      // S3 -> lance DFS (non implemente ce we)
#define PCF_BOUTON_S4        P6      // S4 -> lance DIJKSTRA (non implemente ce we)

// IR finish line
#define PCF_IR_FINISH        P7

// ----------------------------------------------------------------------------
//  Pins PCF8574 U25 (TRIG HC-SR04 + LEDs statut)
// ----------------------------------------------------------------------------
// TRIG des HC-SR04
#define PCF_TRIG_GAUCHE    P0
#define PCF_TRIG_AVANT     P1
#define PCF_TRIG_DROIT     P2

// LEDs statut (HIGH = allumee, LOW = eteinte)
#define PCF_LED_READY      P3        // LE1 : alim / robot pret
#define PCF_LED_RIGHTHAND  P4        // LE2 : right-hand actif
#define PCF_LED_DFS        P5        // LE3 : DFS actif
#define PCF_LED_DIJKSTRA   P6        // LE4 : Dijkstra actif
#define PCF_LED_FINISH     P7        // LE5 : ligne d'arrivee atteinte

// ----------------------------------------------------------------------------
//  Parametres physiques du robot
// ----------------------------------------------------------------------------
#define DIAMETRE_ROUE_MM        80     // Roues WH80 silicone
#define TICKS_PAR_TOUR          971    // FIT0450 encodeur Hall (1 voie = 971-972 ticks)
#define TAILLE_CASE_CM          20     // Taille d'une case du labyrinthe

// Distance parcourue par tick (mm)
//   circonference = pi * D = pi * 80 ≈ 251.3 mm
//   distance / tick = 251.3 / 971 ≈ 0.259 mm
#define MM_PAR_TICK_x1000     259      // mm * 1000 (travailler en entier)

// Ticks pour 20 cm = 200 mm :
//   nb_ticks = 200 / 0.259 ≈ 772
#define TICKS_PAR_CASE          772

// Ticks pour 90° (rotation sur place, moteurs opposes) :
//   Distance parcourue par chaque roue = (pi * entraxe) / 4
//   ENTRAXE_MM = distance entre les deux roues (A MESURER sur le robot reel)
//   TICKS_PAR_90 a calibrer empiriquement, valeur de depart approximative
#define ENTRAXE_MM              110    // A AJUSTER : mesurer precisement
#define TICKS_PAR_90            335    // (pi * 110 / 4) / 0.259 ≈ 334 — a caler

// ----------------------------------------------------------------------------
//  Navigation / seuils de detection
// ----------------------------------------------------------------------------
#define SEUIL_MUR_CM           15      // En dessous = mur detecte
#define MARGE_CENTRAGE_CM       2      // Tolerance de centrage entre murs

// ----------------------------------------------------------------------------
//  Parametres moteurs (PWM ESP8266 = 10 bits = 0..1023)
// ----------------------------------------------------------------------------
#define VITESSE_CROISIERE     800      // Vitesse normale en ligne droite
#define VITESSE_VIRAGE        500      // Vitesse pour rotation sur place
#define VITESSE_CORRECTION    300      // Vitesse pour correction legere

// ----------------------------------------------------------------------------
//  Timing
// ----------------------------------------------------------------------------
#define PULSEIN_TIMEOUT_US    7000     // Timeout pulseIn() HC-SR04 (~1m max)
#define LOOP_DELAY_MS           30     // Delai entre deux cycles de boucle
#define TIMEOUT_MOUVEMENT_MS  5000     // Timeout securite par primitive
#define DEBOUNCE_MS             50     // Anti-rebond boutons

// ----------------------------------------------------------------------------
//  Algorithme — duree max
// ----------------------------------------------------------------------------
#define ALGO_TIMEOUT_MS     600000     // 10 minutes par algo (cf. spec projet)

#endif // CONFIG_H
