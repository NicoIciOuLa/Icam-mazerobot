// ============================================================================
//  hardware.cpp — Implémentation de la couche bas niveau
// ============================================================================
//  Adapté du code POC de centrage (Ajustement_Aller_Tout_Droit_Lisse).
//  Les PCF8574 portent les signaux basse fréquence (TRIG ultrasons, 
//  IN1..IN4 du L298N). Les signaux rapides (ECHO, PWM) sont directs ESP8266.
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include "PCF8574.h"
#include "config.h"
#include "hardware.h"

// ----------------------------------------------------------------------------
//  Instances PCF8574
// ----------------------------------------------------------------------------
static PCF8574 pcfMoteurs(PCF_MOTEURS_ADDR);
static PCF8574 pcfTrig(PCF_TRIG_ADDR);

// ----------------------------------------------------------------------------
//  Initialisation
// ----------------------------------------------------------------------------
void hw_init() {
  Serial.begin(115200);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  // PCF8574 moteurs : IN1..IN4 du L298N
  pcfMoteurs.pinMode(PCF_MOT_GAUCHE_IN1, OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_GAUCHE_IN2, OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_DROIT_IN3,  OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_DROIT_IN4,  OUTPUT);
  pcfMoteurs.begin();

  // PCF8574 TRIG ultrasons
  pcfTrig.pinMode(PCF_TRIG_GAUCHE, OUTPUT);
  pcfTrig.pinMode(PCF_TRIG_AVANT,  OUTPUT);
  pcfTrig.pinMode(PCF_TRIG_DROIT,  OUTPUT);
  pcfTrig.begin();

  // Pins ECHO (direct ESP8266 via level shifter)
  pinMode(PIN_ECHO_GAUCHE, INPUT);
  pinMode(PIN_ECHO_AVANT,  INPUT);
  pinMode(PIN_ECHO_DROIT,  INPUT);

  // Pin IR finish
  pinMode(PIN_IR_FINISH, INPUT);

  // Pins PWM vitesse moteurs
  pinMode(PIN_MOTEUR_GAUCHE_SPEED, OUTPUT);
  pinMode(PIN_MOTEUR_DROIT_SPEED,  OUTPUT);

  hw_stop_moteurs();
}

// ----------------------------------------------------------------------------
//  Lecture HC-SR04 générique
// ----------------------------------------------------------------------------
//  pcfPinTrig  : pin TRIG sur le PCF8574 pcfTrig
//  espPinEcho  : pin ECHO directement sur l'ESP8266
//  Retour      : distance en cm, ou 0 si pas d'écho (hors plage)
// ----------------------------------------------------------------------------
static long hw_read_distance(int pcfPinTrig, int espPinEcho) {
  pcfTrig.digitalWrite(pcfPinTrig, LOW);
  delayMicroseconds(2);
  pcfTrig.digitalWrite(pcfPinTrig, HIGH);
  delayMicroseconds(10);
  pcfTrig.digitalWrite(pcfPinTrig, LOW);

  long duration = pulseIn(espPinEcho, HIGH, PULSEIN_TIMEOUT_US);
  if (duration == 0) return 0;      // Pas d'écho

  // Vitesse du son ~ 343 m/s = 0.034 cm/us ; aller-retour -> /2
  return duration * 0.034 / 2;
}

long hw_read_distance_gauche() {
  return hw_read_distance(PCF_TRIG_GAUCHE, PIN_ECHO_GAUCHE);
}

long hw_read_distance_avant() {
  return hw_read_distance(PCF_TRIG_AVANT, PIN_ECHO_AVANT);
}

long hw_read_distance_droit() {
  return hw_read_distance(PCF_TRIG_DROIT, PIN_ECHO_DROIT);
}

// ----------------------------------------------------------------------------
//  Capteur IR ligne d'arrivée
// ----------------------------------------------------------------------------
//  TODO Nicolas : définir le seuil/logique selon le capteur IR choisi.
//  Si analogique : analogRead(PIN_IR_FINISH) > seuil.
//  Si digital    : digitalRead(PIN_IR_FINISH) == LOW/HIGH selon câblage.
// ----------------------------------------------------------------------------
bool hw_read_finish_line() {
  // Placeholder : à remplacer par la vraie logique quand le capteur sera validé
  return false;
}

// ----------------------------------------------------------------------------
//  Commande moteurs
// ----------------------------------------------------------------------------
//  La direction se met sur le L298N via les pins IN1..IN4 (PCF8574).
//  La vitesse se met en PWM sur ENA/ENB (direct ESP).
//  vitesse : -1023..+1023 (signe = sens)
// ----------------------------------------------------------------------------
void hw_set_moteur_gauche(int vitesse) {
  if (vitesse > 0) {
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN1, HIGH);
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN2, LOW);
  } else if (vitesse < 0) {
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN1, LOW);
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN2, HIGH);
    vitesse = -vitesse;
  } else {
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN1, LOW);
    pcfMoteurs.digitalWrite(PCF_MOT_GAUCHE_IN2, LOW);
  }
  analogWrite(PIN_MOTEUR_GAUCHE_SPEED, vitesse);
}

void hw_set_moteur_droit(int vitesse) {
  if (vitesse > 0) {
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN3, HIGH);
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN4, LOW);
  } else if (vitesse < 0) {
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN3, LOW);
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN4, HIGH);
    vitesse = -