// ============================================================================
//  mouvements.h — Couche 2 : primitives de déplacement
// ============================================================================
//  Les algorithmes de navigation (couche 3) n'appellent que ces fonctions.
//  Elles se chargent de piloter les moteurs et d'utiliser les capteurs
//  pour réaliser des mouvements précis et répétables.
// ============================================================================

#ifndef MOUVEMENTS_H
#define MOUVEMENTS_H

#include <Arduino.h>

// ----------------------------------------------------------------------------
//  Avance le robot d'une case (20 cm) en se recentrant entre les murs.
//  Retourne true si exécuté, false si obstacle détecté.
// ----------------------------------------------------------------------------
bool mv_avancer_case();

// ----------------------------------------------------------------------------
//  Rotation sur place de 90° à droite / à gauche.
//  Retourne true quand la rotation est terminée.
// ----------------------------------------------------------------------------
bool mv_tourner_droite_90();
bool mv_tourner_gauche_90();

// ----------------------------------------------------------------------------
//  Demi-tour sur place (180°).
// ----------------------------------------------------------------------------
bool mv_demi_tour();

// ----------------------------------------------------------------------------
//  Correction de trajectoire : ajuste la trajectoire rectiligne
//  en se centrant entre les murs latéraux via HC-SR04 gauche/droit.
//  À appeler en continu pendant mv_avancer_case().
// ----------------------------------------------------------------------------
void mv_centrer_entre_murs();

// ----------------------------------------------------------------------------
//  Arrêt immédiat.
// ----------------------------------------------------------------------------
void mv_stop();

#endif // MOUVEMENTS_H