// ============================================================================
//  robot_main.ino — Programme principal du robot Icam'aze
// ============================================================================
//  Équipe 14 - ICAM Strasbourg-Europe 2025/2026
//  Titouan Lipovac (PM) · Lucien Riff · Evan Mungur · Nicolas Zsiga-Repetto
//
//  Architecture en 3 couches :
//    Couche 1 (hardware.cpp)   : accès bas niveau (capteurs, moteurs)
//    Couche 2 (mouvements.cpp) : primitives (avancer, tourner, centrer)
//    Couche 3 (right_hand.cpp) : algorithme de navigation
//
//  Ce fichier contient : setup(), loop(), et le master flowchart.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "mouvements.h"
#include "right_hand.h"

// ----------------------------------------------------------------------------
//  États du master flowchart
// ----------------------------------------------------------------------------
enum RobotState {
  STATE_INIT,
  STATE_RIGHT_HAND,
  STATE_DONE,
  STATE_STOPPED
};

static RobotState state = STATE_INIT;
static unsigned long algo_start_time = 0;

// ----------------------------------------------------------------------------
//  setup
// ----------------------------------------------------------------------------
void setup() {
  hw_init();
  delay(500);
  Serial.println();
  Serial.println("===========================================");
  Serial.println("  ICAM'AZE - Robot ready");
  Serial.println("===========================================");

  right_hand_reset();
  algo_start_time = millis();
  state = STATE_RIGHT_HAND;
}

// ----------------------------------------------------------------------------
//  loop — Master flowchart
// ----------------------------------------------------------------------------
void loop() {
  switch (state) {

    // ----- Algorithme main droite -----
    case STATE_RIGHT_HAND: {
      // Timeout global
      if (millis() - algo_start_time > ALGO_TIMEOUT_MS) {
        Serial.println("TIMEOUT right-hand algorithm");
        state = STATE_STOPPED;
        break;
      }
      // Un pas d'algorithme
      bool finished = right_hand_step();
      if (finished) {
        Serial.println("Maze solved via right-hand");
        state = STATE_DONE;
      }
      break;
    }

    // ----- Arrivée atteinte -----
    case STATE_DONE:
      mv_stop();
      state = STATE_STOPPED;
      break;

    // ----- Arrêt définitif -----
    case STATE_STOPPED:
      mv_stop();
      delay(1000);
      break;

    default:
      mv_stop();
      break;
  }

  delay(LOOP_DELAY_MS);
}