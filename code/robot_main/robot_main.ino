// ============================================================================
//  robot_main.ino — Programme principal du robot Icam'aze
// ============================================================================
//  Equipe 14 - ICAM Strasbourg-Europe 2025/2026
//  Titouan Lipovac (PM) · Lucien Riff · Evan Mungur · Nicolas Zsiga-Repetto
//
//  Architecture en 3 couches :
//    Couche 1 (hardware.cpp)   : acces bas niveau (capteurs, moteurs, boutons, LEDs)
//    Couche 2 (mouvements.cpp) : primitives (avancer, tourner, centrer)
//    Couche 3 (right_hand.cpp) : algorithme de navigation
//
//  Sequence d'utilisation :
//    1. Switch S1 ON    -> alim, ESP demarre, setup() s'execute
//    2. LE1 s'allume    -> robot pret, attend un appui bouton
//    3. Appui S2        -> LE2 s'allume, right-hand demarre
//                  S3   -> LE3 s'allume, DFS       (non implemente ce we)
//                  S4   -> LE4 s'allume, Dijkstra  (non implemente ce we)
//    4. Arrivee atteinte-> LED algo eteinte, LE5 s'allume, robot stop definitif
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "mouvements.h"
#include "right_hand.h"

// ----------------------------------------------------------------------------
//  Etats du master flowchart
// ----------------------------------------------------------------------------
enum RobotState {
  STATE_INIT,
  STATE_WAIT_BUTTON,
  STATE_RIGHT_HAND,
  STATE_DFS,        // placeholder, non implemente ce we
  STATE_DIJKSTRA,   // placeholder, non implemente ce we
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

  // LE1 allumee = robot alimenté et pret
  hw_led_ready(true);

  Serial.println();
  Serial.println("===========================================");
  Serial.println("  ICAM'AZE - Robot ready");
  Serial.println("  S2 = Right-hand | S3 = DFS | S4 = Dijkstra");
  Serial.println("===========================================");

  state = STATE_WAIT_BUTTON;
}

// ----------------------------------------------------------------------------
//  loop — Master flowchart
// ----------------------------------------------------------------------------
void loop() {
  switch (state) {

    // ----- Attente d'un appui bouton pour choisir l'algorithme -----
    case STATE_WAIT_BUTTON: {
      int bouton = hw_wait_any_button();   // bloquant jusqu'a appui

      if (bouton == 2) {
        Serial.println("Right-hand started");
        hw_led_righthand(true);
        right_hand_reset();
        algo_start_time = millis();
        state = STATE_RIGHT_HAND;
      }
      else if (bouton == 3) {
        Serial.println("DFS requested (not implemented yet)");
        hw_led_dfs(true);
        algo_start_time = millis();
        state = STATE_DFS;
      }
      else if (bouton == 4) {
        Serial.println("Dijkstra requested (not implemented yet)");
        hw_led_dijkstra(true);
        algo_start_time = millis();
        state = STATE_DIJKSTRA;
      }
      break;
    }

    // ----- Algorithme main droite -----
    case STATE_RIGHT_HAND: {
      // Timeout global
      if (millis() - algo_start_time > ALGO_TIMEOUT_MS) {
        Serial.println("TIMEOUT right-hand algorithm");
        hw_led_righthand(false);
        state = STATE_STOPPED;
        break;
      }
      // Un pas d'algorithme
      bool finished = right_hand_step();
      if (finished) {
        Serial.println("Maze solved via right-hand");
        hw_led_righthand(false);
        hw_led_finish(true);
        state = STATE_DONE;
      }
      break;
    }

    // ----- DFS (placeholder, non implemente) -----
    case STATE_DFS: {
      // TODO improvement week : implementer DFS
      // Pour l'instant, on eteint la LED et on revient en attente
      delay(2000);
      hw_led_dfs(false);
      state = STATE_WAIT_BUTTON;
      break;
    }

    // ----- Dijkstra (placeholder, non implemente) -----
    case STATE_DIJKSTRA: {
      // TODO improvement week : implementer Dijkstra
      delay(2000);
      hw_led_dijkstra(false);
      state = STATE_WAIT_BUTTON;
      break;
    }

    // ----- Arrivee atteinte -----
    case STATE_DONE:
      mv_stop();
      // LE5 reste allumee pour signaler le succes
      state = STATE_STOPPED;
      break;

    // ----- Arret definitif -----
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
