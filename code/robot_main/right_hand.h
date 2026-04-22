// ============================================================================
//  right_hand.h — Couche 3 : algorithme de la main droite
// ============================================================================
//  Stratégie exploration classique : suit le mur de droite.
//  À chaque case : si droite libre -> tourner droite et avancer
//                  sinon si devant libre -> avancer
//                  sinon si gauche libre -> tourner gauche et avancer
//                  sinon -> demi-tour
// ============================================================================

#ifndef RIGHT_HAND_H
#define RIGHT_HAND_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Exécute un "pas" de l'algorithme main droite.
//  À appeler en boucle depuis loop() tant que l'arrivée n'est pas atteinte.
//  Retourne true quand la ligne d'arrivée est détectée.
// ----------------------------------------------------------------------------
bool right_hand_step();

// ----------------------------------------------------------------------------
//  Réinitialise l'état interne de l'algorithme (compteurs, détection loop...).
//  À appeler avant de lancer / relancer l'algorithme.
// ----------------------------------------------------------------------------
void right_hand_reset();

#endif // RIGHT_HAND_H