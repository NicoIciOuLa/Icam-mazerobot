// ============================================================================
//  mouvements.cpp — Implementation des primitives de deplacement
// ============================================================================
//  Methode principale : comptage de ticks d'encodeurs.
//  Fallback securite : timeout pour ne jamais bloquer si encodeurs HS.
//  A prevoir (dimanche) : correction sensorielle post-rotation via HC-SR04.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "mouvements.h"

// ----------------------------------------------------------------------------
//  mv_avancer_case
// ----------------------------------------------------------------------------
//  Avance d'une case (TAILLE_CASE_CM = 20 cm) en comptant les ticks.
//  Pendant le mouvement : correction de trajectoire via HC-SR04.
//  Retour : true si OK, false si obstacle devant detecte.
// ----------------------------------------------------------------------------
bool mv_avancer_case() {
  hw_reset_ticks();
  unsigned long t_start = millis();

  while (true) {
    // Securite : mur devant trop proche
    long d_avant = hw_read_distance_avant();
    if (d_avant > 0 && d_avant < SEUIL_MUR_CM) {
      mv_stop();
      return false;
    }

    // Condition d'arret : on a parcouru TICKS_PAR_CASE
    // On prend la moyenne des deux roues pour tolerer un leger glissement
    long ticks_avg = (hw_get_ticks_gauche() + hw_get_ticks_droit()) / 2;
    if (ticks_avg >= TICKS_PAR_CASE) {
      mv_stop();
      return true;
    }

    // Securite : timeout global (encodeur mort ou glissement total)
    if (millis() - t_start > TIMEOUT_MOUVEMENT_MS) {
      mv_stop();
      Serial.println("TIMEOUT mv_avancer_case");
      return false;
    }

    // Avance + correction trajectoire
    mv_centrer_entre_murs();
    delay(LOOP_DELAY_MS);
  }
}

// ----------------------------------------------------------------------------
//  mv_centrer_entre_murs
// ----------------------------------------------------------------------------
//  Reprise de la logique du POC Ajustement_Aller_Tout_Droit_Lisse.
//  Si un des 2 capteurs lateraux ne voit rien (0 = hors plage), on garde
//  tout droit.
// ----------------------------------------------------------------------------
void mv_centrer_entre_murs() {
  long d_gauche = hw_read_distance_gauche();
  long d_droit  = hw_read_distance_droit();

  if (d_gauche == 0 || d_droit == 0) {
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CROISIERE);
    return;
  }

  if (d_gauche < MARGE_CENTRAGE_CM) {
    // Trop pres a gauche -> vire a droite
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CORRECTION);
  }
  else if (d_droit < MARGE_CENTRAGE_CM) {
    // Trop pres a droite -> vire a gauche
    hw_set_moteur_gauche(VITESSE_CORRECTION);
    hw_set_moteur_droit(VITESSE_CROISIERE);
  }
  else {
    hw_set_moteur_gauche(VITESSE_CROISIERE);
    hw_set_moteur_droit(VITESSE_CROISIERE);
  }
}

// ----------------------------------------------------------------------------
//  Rotations 90° par comptage de ticks
// ----------------------------------------------------------------------------
//  Rotation sur place : moteurs opposes. Un fait autant de ticks que l'autre.
//  TODO dimanche : ajouter une correction HC-SR04 post-rotation pour verifier
//  le parallelisme avec les murs.
// ----------------------------------------------------------------------------
static bool _rotation_ticks(int vitesse_gauche, int vitesse_droit) {
  hw_reset_ticks();
  unsigned long t_start = millis();

  hw_set_moteur_gauche(vitesse_gauche);
  hw_set_moteur_droit(vitesse_droit);

  while (true) {
    long ticks_avg = (hw_get_ticks_gauche() + hw_get_ticks_droit()) / 2;
    if (ticks_avg >= TICKS_PAR_90) {
      mv_stop();
      return true;
    }

    // Securite : timeout
    if (millis() - t_start > TIMEOUT_MOUVEMENT_MS) {
      mv_stop();
      Serial.println("TIMEOUT rotation");
      return false;
    }
    delay(5);
  }
}

bool mv_tourner_droite_90() {
  return _rotation_ticks(VITESSE_VIRAGE, -VITESSE_VIRAGE);
}

bool mv_tourner_gauche_90() {
  return _rotation_ticks(-VITESSE_VIRAGE, VITESSE_VIRAGE);
}

bool mv_demi_tour() {
  // Demi-tour = 2 x 90°. On fait 2 rotations successives pour eviter
  // un TICKS_PAR_180 mal calibre, et pour pouvoir inserer une correction
  // capteurs entre les deux plus tard.
  bool ok1 = mv_tourner_droite_90();
  delay(100);
  bool ok2 = mv_tourner_droite_90();
  return ok1 && ok2;
}

// ----------------------------------------------------------------------------
//  Arret
// ----------------------------------------------------------------------------
void mv_stop() {
  hw_stop_moteurs();
}
