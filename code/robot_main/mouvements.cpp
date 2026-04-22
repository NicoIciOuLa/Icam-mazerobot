// ============================================================================
//  mouvements.cpp — Implémentation des primitives de déplacement
// ============================================================================
//  Chaque fonction encapsule un mouvement précis du robot.
//  Les détails d'implémentation (durées, corrections, etc.) seront ajustés
//  empiriquement lors des tests terrain.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "mouvements.h"

// ----------------------------------------------------------------------------
//  mv_avancer_case
// ----------------------------------------------------------------------------
//  Avance d'exactement une case (TAILLE_CASE_CM = 20 cm) en restant centré.
//
//  Deux stratégies possibles pour mesurer les 20 cm :
//    A) Par temps : vitesse constante * durée étalonnée (simple, imprécis)
//    B) Par encodeurs : compter les ticks (précis, nécessite POC encodeurs)
//
//  TODO Nicolas :
//    1. Choisir la stratégie (A ou B) selon disponibilité encodeurs samedi
//    2. Calibrer la durée/nb ticks pour faire exactement 20 cm
//    3. Pendant le mouvement, appeler mv_centrer_entre_murs() en boucle
//    4. S'arrêter si hw_read_distance_avant() < SEUIL_MUR_CM (sécurité)
// ----------------------------------------------------------------------------
bool mv_avancer_case() {
  // --- Stratégie A provisoire : temps fixe ---
  // À calibrer empiriquement : combien de ms pour 20 cm à VITESSE_CROISIERE ?
  const unsigned long DUREE_MS = 1500;   // À CALIBRER

  unsigned long t_start = millis();
  while (millis() - t_start < DUREE_MS) {
    // Sécurité : mur devant
    long d_avant = hw_read_distance_avant();
    if (d_avant > 0 && d_avant < SEUIL_MUR_CM) {
      mv_stop();
      return false;
    }
    // Avance + correction de trajectoire
    mv_centrer_entre_murs();
    delay(LOOP_DELAY_MS);
  }
  mv_stop();
  return true;
}

// ----------------------------------------------------------------------------
//  mv_centrer_entre_murs
// ----------------------------------------------------------------------------
//  Ajuste la trajectoire pour rester centré entre les deux murs latéraux.
//  Logique reprise du POC Ajustement_Aller_Tout_Droit_Lisse.
// ----------------------------------------------------------------------------
void mv_centrer_entre_murs() {
  long d_gauche = hw_read_distance_gauche();
  long d_droit  = hw_read_distance_droit();

  // Si un mur manque (couloir ouvert d'un côté), on garde tout droit
  if (d_gauche == 0 || d_droit == 0) {
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CROISIERE);
    return;
  }

  // Trop près du mur gauche : on vire légèrement à droite
  if (d_gauche < MARGE_CENTRAGE_CM) {
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CORRECTION);
  }
  // Trop près du mur droit : on vire légèrement à gauche
  else if (d_droit < MARGE_CENTRAGE_CM) {
    hw_set_moteur_gauche(VITESSE_CORRECTION);
    hw_set_moteur_droit(VITESSE_CROISIERE);
  }
  // Bien centré : tout droit
  else {
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CROISIERE);
  }
}

// ----------------------------------------------------------------------------
//  Rotations
// ----------------------------------------------------------------------------
//  TODO Nicolas :
//    Stratégie A : rotation par temps (DUREE_90 à calibrer)
//    Stratégie B : rotation par MPU-6050 (précis, nécessite POC gyro)
//    Stratégie C : rotation par encodeurs différentiels
// ----------------------------------------------------------------------------
bool mv_tourner_droite_90() {
  const unsigned long DUREE_MS = 500;    // À CALIBRER

  hw_set_moteur_gauche( VITESSE_VIRAGE);
  hw_set_moteur_droit(-VITESSE_VIRAGE);
  delay(DUREE_MS);
  mv_stop();
  return true;
}

bool mv_tourner_gauche_90() {
  const unsigned long DUREE_MS = 500;    // À CALIBRER

  hw_set_moteur_gauche(-VITESSE_VIRAGE);
  hw_set_moteur_droit( VITESSE_VIRAGE);
  delay(DUREE_MS);
  mv_stop();
  return true;
}

bool mv_demi_tour() {
  const unsigned long DUREE_MS = 1000;   // À CALIBRER (2x rotation 90°)

  hw_set_moteur_gauche( VITESSE_VIRAGE);
  hw_set_moteur_droit(-VITESSE_VIRAGE);
  delay(DUREE_MS);
  mv_stop();
  return true;
}

// ----------------------------------------------------------------------------
//  Arrêt
// ----------------------------------------------------------------------------
void mv_stop() {
  hw_stop_moteurs();
}