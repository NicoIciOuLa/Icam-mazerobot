// ============================================================================
//  hardware.cpp — Implementation de la couche bas niveau
// ============================================================================
//  - I2C via PCF8574 U19 (0x24 : moteurs + IR + boutons)
//                et U25 (0x25 : TRIG HC-SR04 + LEDs)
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
static PCF8574 pcfU19(PCF_U19_ADDR);   // Moteurs + IR + Boutons
static PCF8574 pcfU25(PCF_U25_ADDR);   // TRIG + LEDs

// ----------------------------------------------------------------------------
//  Compteurs d'encodeurs (modifies par ISR, donc volatile)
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

  // ----- PCF8574 U19 : moteurs + IR + boutons -----
  pcfU19.pinMode(PCF_MOT_GAUCHE_IN1, OUTPUT);
  pcfU19.pinMode(PCF_MOT_GAUCHE_IN2, OUTPUT);
  pcfU19.pinMode(PCF_MOT_DROIT_IN3,  OUTPUT);
  pcfU19.pinMode(PCF_MOT_DROIT_IN4,  OUTPUT);
  pcfU19.pinMode(PCF_BOUTON_S2,      INPUT);
  pcfU19.pinMode(PCF_BOUTON_S3,      INPUT);
  pcfU19.pinMode(PCF_BOUTON_S4,      INPUT);
  pcfU19.pinMode(PCF_IR_FINISH,      INPUT);
  pcfU19.begin();

  // ----- PCF8574 U25 : TRIG + LEDs -----
  pcfU25.pinMode(PCF_TRIG_GAUCHE,    OUTPUT);
  pcfU25.pinMode(PCF_TRIG_AVANT,     OUTPUT);
  pcfU25.pinMode(PCF_TRIG_DROIT,     OUTPUT);
  pcfU25.pinMode(PCF_LED_READY,      OUTPUT);
  pcfU25.pinMode(PCF_LED_RIGHTHAND,  OUTPUT);
  pcfU25.pinMode(PCF_LED_DFS,        OUTPUT);
  pcfU25.pinMode(PCF_LED_DIJKSTRA,   OUTPUT);
  pcfU25.pinMode(PCF_LED_FINISH,     OUTPUT);
  pcfU25.begin();

  // Eteindre toutes les LEDs au demarrage
  hw_led_ready(false);
  hw_led_righthand(false);
  hw_led_dfs(false);
  hw_led_dijkstra(false);
  hw_led_finish(false);

  // ----- Pins ECHO direct ESP8266 -----
  pinMode(PIN_ECHO_GAUCHE, INPUT);
  pinMode(PIN_ECHO_AVANT,  INPUT);
  pinMode(PIN_ECHO_DROIT,  INPUT);

  // ----- Pins PWM vitesse moteurs -----
  pinMode(PIN_MOTEUR_GAUCHE_SPEED, OUTPUT);
  pinMode(PIN_MOTEUR_DROIT_SPEED,  OUTPUT);

  // ----- Encodeurs : interruptions sur RX/TX -----
  // ATTENTION : les switches physiques doivent etre ON pour que ca marche.
  // Et Serial.print ne doit pas etre utilise en parallele (GPIO1/3 occupees).
  pinMode(PIN_ENCODER_GAUCHE, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DROIT,  INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_GAUCHE), isr_encoder_gauche, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_DROIT),  isr_encoder_droit,  RISING);

  hw_stop_moteurs();
  hw_reset_ticks();
}

// ----------------------------------------------------------------------------
//  Lecture HC-SR04 generique
// ----------------------------------------------------------------------------
static long hw_read_distance(int pcfPinTrig, int espPinEcho) {
  pcfU25.digitalWrite(pcfPinTrig, LOW);
  delayMicroseconds(2);
  pcfU25.digitalWrite(pcfPinTrig, HIGH);
  delayMicroseconds(10);
  pcfU25.digitalWrite(pcfPinTrig, LOW);

  long duration = pulseIn(espPinEcho, HIGH, PULSEIN_TIMEOUT_US);
  if (duration == 0) return 0;    // Pas d'echo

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
//  Convention supposee : LOW quand bande reflechissante detectee.
//  A INVERSER si le comportement reel est contraire.
// ----------------------------------------------------------------------------
bool hw_read_finish_line() {
  return (pcfU19.digitalRead(PCF_IR_FINISH) == LOW);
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
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN1, HIGH);
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN2, LOW);
  } else if (vitesse < 0) {
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN1, LOW);
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN2, HIGH);
    vitesse = -vitesse;
  } else {
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN1, LOW);
    pcfU19.digitalWrite(PCF_MOT_GAUCHE_IN2, LOW);
  }
  analogWrite(PIN_MOTEUR_GAUCHE_SPEED, vitesse);
}

void hw_set_moteur_droit(int vitesse) {
  if (vitesse > 0) {
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN3, HIGH);
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN4, LOW);
  } else if (vitesse < 0) {
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN3, LOW);
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN4, HIGH);
    vitesse = -vitesse;
  } else {
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN3, LOW);
    pcfU19.digitalWrite(PCF_MOT_DROIT_IN4, LOW);
  }
  analogWrite(PIN_MOTEUR_DROIT_SPEED, vitesse);
}

void hw_stop_moteurs() {
  hw_set_moteur_gauche(0);
  hw_set_moteur_droit(0);
}

// ----------------------------------------------------------------------------
//  Boutons (pull-down : HIGH = presse, LOW = relache)
// ----------------------------------------------------------------------------
bool hw_read_button_S2() { return (pcfU19.digitalRead(PCF_BOUTON_S2) == HIGH); }
bool hw_read_button_S3() { return (pcfU19.digitalRead(PCF_BOUTON_S3) == HIGH); }
bool hw_read_button_S4() { return (pcfU19.digitalRead(PCF_BOUTON_S4) == HIGH); }

// ----------------------------------------------------------------------------
//  hw_wait_any_button
// ----------------------------------------------------------------------------
//  Attend qu'un bouton soit presse (bloquant, avec anti-rebond).
//  Retourne 2, 3 ou 4 selon le bouton presse.
// ----------------------------------------------------------------------------
int hw_wait_any_button() {
  while (true) {
    if (hw_read_button_S2()) {
      delay(DEBOUNCE_MS);
      if (hw_read_button_S2()) {
        while (hw_read_button_S2()) delay(10);   // attendre relachement
        return 2;
      }
    }
    if (hw_read_button_S3()) {
      delay(DEBOUNCE_MS);
      if (hw_read_button_S3()) {
        while (hw_read_button_S3()) delay(10);
        return 3;
      }
    }
    if (hw_read_button_S4()) {
      delay(DEBOUNCE_MS);
      if (hw_read_button_S4()) {
        while (hw_read_button_S4()) delay(10);
        return 4;
      }
    }
    delay(20);
  }
}

// ----------------------------------------------------------------------------
//  LEDs (HIGH = allumee, LOW = eteinte)
// ----------------------------------------------------------------------------
void hw_led_ready(bool on)      { pcfU25.digitalWrite(PCF_LED_READY,     on ? HIGH : LOW); }
void hw_led_righthand(bool on)  { pcfU25.digitalWrite(PCF_LED_RIGHTHAND, on ? HIGH : LOW); }
void hw_led_dfs(bool on)        { pcfU25.digitalWrite(PCF_LED_DFS,       on ? HIGH : LOW); }
void hw_led_dijkstra(bool on)   { pcfU25.digitalWrite(PCF_LED_DIJKSTRA,  on ? HIGH : LOW); }
void hw_led_finish(bool on)     { pcfU25.digitalWrite(PCF_LED_FINISH,    on ? HIGH : LOW); }

void hw_led_all_algos_off() {
  hw_led_righthand(false);
  hw_led_dfs(false);
  hw_led_dijkstra(false);
}
