  #include "Arduino.h"
  #include "PCF8574.h" // Bibliothèque pour les extenseurs de ports

  const int speedA = D5; // Vitesse moteur gauche
  const int speedB = D6; // Vitesse moteur droit

  // Adresses I2C (à vérifier selon les branchements A0,A1,A2 sur le schéma)

  PCF8574 pcfMoteurs(0x20); 
  PCF8574 pcfTrig(0x21); 

  // Pins ECHO (branchés directement sur l'ESP8266 via le convertisseur)
  const int echoGauche = D3;  // (ESP) D3 <-- (U18) D1 <-- B1 (+5V) (TXB0108) <-- echo (U6)
  // "const int echoAvant  = D4;" pas utile pour seulement se centrer, par contre on le mettra au même endroit dans le code définitif car utilisé dans d'autres fonction  // (ESP) D4 <-- (U18) D2 <-- B2 (+5V) (TXB0108) <-- echo (U13)
  const int echoDroit  = D7; // (ESP) D7 <-- (U18) D2 <-- B3 (+5V) (TXB0108) <-- echo (U14)

  void setup() {
    Serial.begin(115200);
    Wire.begin(D2, D1); // SDA = D2 (broche 30), SCL = D1 (broche 29)

    // Configurer les pins du PCF8574 pour les moteurs
    pcfMoteurs.pinMode(P0, OUTPUT); // INPUT1
    pcfMoteurs.pinMode(P1, OUTPUT); // INPUT2
    pcfMoteurs.pinMode(P2, OUTPUT); // INPUT3
    pcfMoteurs.pinMode(P3, OUTPUT); // INPUT4
    pcfMoteurs.begin();

    // Configurer les TRIG sur l'autre PCF8574
    pcfTrig.pinMode(P0, OUTPUT); // TRIG1
    // "pcfTrig.pinMode(P1, OUTPUT);" Configure l'envoi du signal pour le capteur avant. Pas utile pour la fonction de redressement mais sera placé à cette endroit dans le code final car utilisé dans d'autres fonction // TRIG2
    pcfTrig.pinMode(P2, OUTPUT); // TRIG3
    pcfTrig.begin();

    // Configurer les ECHO sur l'ESP8266
    pinMode(echoGauche, INPUT);
    // "pinMode(echoAvant, INPUT);" " Configure la réception du signal pour le capteur avant. Pas utile pour la fonction de redressement mais sera placé à cette endroit dans le code final car utilisé dans d'autres fonction 
    pinMode(echoDroit, INPUT);

    pinMode(speedA, OUTPUT);
    pinMode(speedB, OUTPUT);  
  }

  // Fonction de lecture de distance via PCF8574
  long getDistance(int pcfPin, int echoPin) {  //long = int pour très grand entier
    pcfTrig.digitalWrite(pcfPin, LOW);
    delayMicroseconds(2);
    pcfTrig.digitalWrite(pcfPin, HIGH);
    delayMicroseconds(10);
    pcfTrig.digitalWrite(pcfPin, LOW);
    
    long duration = pulseIn(echoPin, HIGH, 7000); // Timeout de 7ms si on ne reçois rien pendant cette durée. // Timeout minimum pour 1mètre car max range du cahier des charges et du labyrinthe 
    return duration * 0.034 / 2; // vitesse du son en cm/s.10^-6 = 0.034 // Diviser par 2 car aller-retour de l'onde
  }
  
  void piloterRobot(int vitesseG, int vitesseD) {
    // définir la vitesse
    pcfMoteurs.digitalWrite(P0, HIGH); // INPUT1
    pcfMoteurs.digitalWrite(P1, LOW);  // INPUT2
    pcfMoteurs.digitalWrite(P2, HIGH); // INPUT3
    pcfMoteurs.digitalWrite(P3, LOW);  // INPUT4

    // Puissance modulée (PWM)
  
    analogWrite(speedA, vitesseG);
    analogWrite(speedB, vitesseD);
  }
  void loop() {
    long distG = getDistance(P0, echoGauche);
    // On compte sur la fonction Right hand pour arrêter le robot si il détecte un mur devant nous
    long distD = getDistance(P2, echoDroit);

    int vitesseBase = 800;  // Vitesse pour aller tout droit
    int vitesseReduite = 300; // Vitesse pour rectifier l'alignement


    // Logique de centrage simple
    // Couloir de 20cm au minimum entre les 2 poteaux en allu et légèrement plus ailleurs, robot de 14cm avec les capteurs à ultrasons droite et gauche placé à l'extrémité. Il reste doc idéalement 3cm de chaque côté --> Si on est à moins de 2cm de chacun des murs on estime être sufiisament centré.
    
    if (distG < 2) {
      // Si l'espace à gauche est inférieur à 2cm, on vire à droite
      actionMoteurs(HIGH, LOW, LOW, HIGH); 
    } else if (distD < 2) {
      // Si l'espace à droite est inférieur à 2cm, on vire à gauche
      actionMoteurs(LOW, HIGH, HIGH, LOW);
    } else {
      // Sinon cela veut dire que l'on est suffisament centré pour aller tout droit
      actionMoteurs(HIGH, LOW, HIGH, LOW);
    }
    delay(30);  // délai de 30 ms pour éviter au maximum les échos résiduels entre 2 émissions et que le robot ne se réajuste pas en permanence.
  }

    void actionMoteurs(int in1, int in2, int in3, int in4) {
      pcfMoteurs.digitalWrite(P0, in1);
      pcfMoteurs.digitalWrite(P1, in2);
      pcfMoteurs.digitalWrite(P2, in3);
      pcfMoteurs.digitalWrite(P3, in4);
  }