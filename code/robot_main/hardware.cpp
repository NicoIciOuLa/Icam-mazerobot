// ============================================================================
//  hardware.cpp — Implémentation de la couche bas niveau
// ============================================================================
//  - I2C via PCF8574 U19 (0x24 : moteurs + IR) et U25 (0x25 : TRIG HC-SR04)
//  - HC-SR04 ECHO direct sur ESP8266 (via level shifter TXB0108)
//  - Encodeurs Hall : 1 fil par moteur sur RX/TX avec switches physiques
//  - L298N : IN1..IN4 via U19 P0-P3, ENA/ENB en PWM direct sur D5/D6
// ============================================================================

#include <Arduino.h>
#include <Wire.h>
#include "PCF8574.h"
#include "config.h"
#include "hardware.h"

// ----------------------------------------------------------------------------
//  Instances PCF8574
// ----------------------------------------------------------------------------
static PCF8574 pcfMoteurs(PCF_MOTEURS_ADDR);   // U19
static PCF8574 pcfTrig(PCF_TRIG_ADDR);         // U25

// ----------------------------------------------------------------------------
//  Compteurs d'encodeurs (modifiés par ISR, donc volatile)
// ----------------------------------------------------------------------------
static volatile long ticks_gauche = 0;
static volatile long ticks_droit  = 0;

// ISR des encodeurs (IRAM_ATTR obligatoire sur ESP8266 pour les ISR)
void IRAM_ATTR isr_encoder_gauche() { ticks_gauche++; }
void IRAM_ATTR isr_encoder_droit()  { ticks_droit++;  }

// ----------------------------------------------------------------------------
//  Initialisation
// ----------------------------------------------------------------------------
void hw_init() {
  Serial.begin(115200);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  // ----- PCF8574 U19 : moteurs + IR -----
  pcfMoteurs.pinMode(PCF_MOT_GAUCHE_IN1, OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_GAUCHE_IN2, OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_DROIT_IN3,  OUTPUT);
  pcfMoteurs.pinMode(PCF_MOT_DROIT_IN4,  OUTPUT);
  pcfMoteurs.pinMode(PCF_IR_FINISH,      INPUT);
  pcfMoteurs.begin();

  // ----- PCF8574 U25 : TRIG des HC-SR04 -----
  pcfTrig.pinMode(PCF_TRIG_GAUCHE, OUTPUT);
  pcfTrig.pinMode(PCF_TRIG_AVANT,  OUTPUT);
  pcfTrig.pinMode(PCF_TRIG_DROIT,  OUTPUT);
  pcfTrig.begin();

  // ----- Pins ECHO direct ESP8266 -----
  pinMode(PIN_ECHO_GAUCHE, INPUT);
  pinMode(PIN_ECHO_AVANT,  INPUT);
  pinMode(PIN_ECHO_DROIT,  INPUT);

  // ----- Pins PWM vitesse moteurs -----
  pinMode(PIN_MOTEUR_GAUCHE_SPEED, OUTPUT);
  pinMode(PIN_MOTEUR_DROIT_SPEED,  OUTPUT);

  // ----- Encodeurs : interruptions sur RX/TX -----
  // ATTENTION : les switches physiques doivent être ON pour que ça marche.
  // Et Serial.print ne doit pas être utilisé en parallèle (GPIO1/3 occupées).
  pinMode(PIN_ENCODER_GAUCHE, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DROIT,  INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_GAUCHE), isr_encoder_gauche, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_DROIT),  isr_encoder_droit,  RISING);

  hw_stop_moteurs();
  hw_reset_ticks();
}

// ----------------------------------------------------------------------------
//  Lecture HC-SR04 générique
// ----------------------------------------------------------------------------
static long hw_read_distance(int pcfPinTrig, int espPinEcho) {
  pcfTrig.digitalWrite(pcfPinTrig, LOW);
  delayMicroseconds(2);
  pcfTrig.digitalWrite(pcfPinTrig, HIGH);
  delayMicroseconds(10);
  pcfTrig.digitalWrite(pcfPinTrig, LOW);

  long duration = pulseIn(espPinEcho, HIGH, PULSEIN_TIMEOUT_US);
  if (duration == 0) return 0;    // Pas d'écho

  // Vitesse du son ~ 343 m/s = 0.034 cm/us ; /2 car aller-retour
  return duration * 0.034 / 2;
}

long hw_read_distance_gauche() { return hw_read_distance(PCF_TRIG_GAUCHE, PIN_ECHO_GAUCHE); }
long hw_read_distance_avant()  { return hw_read_distance(PCF_TRIG_AVANT,  PIN_ECHO_AVANT);  }
long hw_read_distance_droit()  { return hw_read_distance(PCF_TRIG_DROIT,  PIN_ECHO_DROIT);  }

// ----------------------------------------------------------------------------
//  IR finish line (LM393 via PCF8574 U19 P7)
// ----------------------------------------------------------------------------
//  Le LM393 sort un signal logique (HIGH ou LOW selon comparateur et seuil).
//  Convention supposée : LOW quand bande réfléchissante détectée.
//  À INVERSER si le comportement réel est contraire.
// ----------------------------------------------------------------------------
bool hw_read_finish_line() {
  return (pcfMoteurs.digitalRead(PCF_IR_FINISH) == LOW);
}

// ----------------------------------------------------------------------------
//  Encodeurs
// ----------------------------------------------------------------------------
long hw_get_ticks_gauche() { return ticks_gauche; }
long hw_get_ticks_droit()  { return ticks_droit;  }

void hw_reset_ticks() {
  noInterrupts();
  ticks_gauche = 0;
  ticks_droit  = 0;
  interrupts();
}

// ----------------------------------------------------------------------------
//  Commande moteurs
// ----------------------------------------------------------------------------
//  Direction sur le L298N via IN1..IN4 (PCF8574 U19).
//  Vitesse PWM sur ENA/ENB (direct ESP).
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
    vitesse = -vitesse;
  } else {
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN3, LOW);
    pcfMoteurs.digitalWrite(PCF_MOT_DROIT_IN4, LOW);
  }
  analogWrite(PIN_MOTEUR_DROIT_SPEED, vitesse);
}

void hw_stop_moteurs() {
  hw_set_moteur_gauche(0);
  hw_set_moteur_droit(0);
}
