// --- Configuration des Pins ---
// Moteurs (pour un L298N)
const int motorLeftFwd = 5;
const int motorLeftRev = 6;
const int motorRightFwd = 9;
const int motorRightRev = 10;

// Capteurs de distance (ultrason)
const int ps0_pin = 13; // Avant Droit
const int ps7_pin = 14; // Avant Gauche
const int ps2_pin = 15; // Côté Droit

// Capteur de sol (IR)
const int gs1_pin = 16;

// --- Paramètres ---
const int MAX_SPEED = 180; // Valeur entre 0 et 255
const int TURN_SPEED = 150;
const int RED_THRESHOLD_LOW = 850;  // À ajuster selon tes tests réels
const int RED_THRESHOLD_HIGH = 910;

unsigned long steps = 0;

void setup() {
  Serial.begin(9600);
  
  // Configuration des moteurs
  pinMode(motorLeftFwd, OUTPUT);
  pinMode(motorLeftRev, OUTPUT);
  pinMode(motorRightFwd, OUTPUT);
  pinMode(motorRightRev, OUTPUT);
  
  // Les capteurs analogiques n'ont pas besoin de pinMode spécifique, 
  // mais c'est une bonne pratique.
  pinMode(ps0_pin, INPUT);
  pinMode(ps7_pin, INPUT);
  pinMode(ps2_pin, INPUT);
  pinMode(gs1_pin, INPUT);
}

// Fonction pour contrôler les moteurs facilement
void setMotors(int left, int right) {
  if (left >= 0) {
    analogWrite(motorLeftFwd, left);
    analogWrite(motorLeftRev, 0);
  } else {
    analogWrite(motorLeftFwd, 0);
    analogWrite(motorLeftRev, -left);
  }

  if (right >= 0) {
    analogWrite(motorRightFwd, right);
    analogWrite(motorRightRev, 0);
  } else {
    analogWrite(motorRightFwd, 0);
    analogWrite(motorRightRev, -right);
  }
}

void loop() {
  // 1. Lecture du capteur de sol
  int valGround = analogRead(gs1_pin);

  // 2. CONDITION D'ARRÊT (Détection du Rouge/Ligne d'arrivée)
  if (steps > 100 && (valGround > RED_THRESHOLD_LOW && valGround < RED_THRESHOLD_HIGH)) {
    Serial.print("Arrivée détectée ! Valeur : ");
    Serial.println(valGround);
    
    // Continuer tout droit un court instant pour entrer dans la case
    setMotors(MAX_SPEED, MAX_SPEED);
    delay(2200); // Équivalent de ton attendre(2.2)
    
    // Stop définitif
    setMotors(0, 0);
    while (true); // Bloque le programme ici
  }
  
  steps++;

  // 3. Logique de suivi de mur (Wall Following)
  int front_right = analogRead(ps0_pin);
  int front_left = analogRead(ps7_pin);
  int right_side = analogRead(ps2_pin);

  int left_speed, right_speed;

  // attention au seuil de détection
  // attention à la valeur analogique
  // attention au signe de la valeur

  int obstacle_threshold = 300; // à modifier en tatonant pour suffisament se centrer

  if (front_right > obstacle_threshold || front_left > obstacle_threshold) {
    // Virage sur place à gauche (car obstacle devant)
    left_speed = -TURN_SPEED;
    right_speed = TURN_SPEED;
  } 
  else if (right_side > obstacle_threshold) {
    // Le mur est à droite, on avance droit
    left_speed = MAX_SPEED;
    right_speed = MAX_SPEED;
  } 
  else {
    // On ne voit plus le mur à droite, on tourne doucement vers la droite pour le retrouver
    left_speed = MAX_SPEED;
    right_speed = MAX_SPEED * 0.2;
  }

  setMotors(left_speed, right_speed);
  
  delay(20); // Petit délai pour stabiliser la boucle (équivalent TIME_STEP)
}