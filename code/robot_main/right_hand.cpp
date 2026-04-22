// ============================================================================
//  right_hand.cpp — Implémentation de l'algorithme main droite
// ============================================================================
//  À chaque appel de right_hand_step(), le robot réalise UN mouvement :
//    - Lit les 3 capteurs (gauche, avant, droit)
//    - Décide de la direction selon la règle "priorité droite"
//    - Exécute le mouvement via les primitives de mouvements.cpp
//  Si la ligne d'arrivée est détectée, retourne true pour arrêter la boucle.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "mouvements.h"
#include "right_hand.h"

// ----------------------------------------------------------------------------
//  État interne (pour debug / anti-loop futur)
// ----------------------------------------------------------------------------
static unsigned long nb_pas = 0;

void right_hand_reset() {
  nb_pas = 0;
}

// ----------------------------------------------------------------------------
//  right_hand_step
// ----------------------------------------------------------------------------
bool right_hand_step() {
  // 1. Ligne d'arrivée ?
  if (hw_read_finish_line()) {
    mv_stop();
    Serial.println("FINISH LINE DETECTED");
    return true;
  }

  // 2. Lecture capteurs
  long d_gauche = hw_read_distance_gauche();
  long d_avant  = hw_read_distance_avant();
  long d_droit  = hw_read_distance_droit();

  nb_pas++;
  Serial.printf("Pas %lu | G=%ld A=%ld D=%ld cm\n",
                nb_pas, d_gauche, d_avant, d_droit);

  // 3. Décision "main droite"
  //    Priorité : droite > avant > gauche > demi-tour
  bool droit_libre  = (d_droit  == 0) || (d_droit  > SEUIL_MUR_CM);
  bool avant_libre  = (d_avant  == 0) || (d_avant  > SEUIL_MUR_CM);
  bool gauche_libre = (d_gauche == 0) || (d_gauche > SEUIL_MUR_CM);

  if (droit_libre) {
    Serial.println("-> Tourner DROITE puis avancer");
    mv_tourner_droite_90();
    mv_avancer_case();
  }
  else if (avant_libre) {
    Serial.println("-> AVANCER");
    mv_avancer_case();
  }
  else if (gauche_libre) {
    Serial.println("-> Tourner GAUCHE puis avancer");
    mv_tourner_gauche_90();
    mv_avancer_case();
  }
  else {
    Serial.println("-> Cul-de-sac, DEMI-TOUR");
    mv_demi_tour();
    mv_avancer_case();
  }

  return false;
}