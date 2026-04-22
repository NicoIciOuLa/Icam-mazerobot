// ===== PINS =====
const int ENA = D5;
const int IN1 = D1;
const int IN2 = D2;
const int ENC_LEFT = D3;

const int ENB = D6;
const int IN3 = D7;
const int IN4 = D8;
const int ENC_RIGHT = D4;

// ===== VARIABLES =====
volatile long ticksLeft = 0;
volatile long ticksRight = 0;

// ===== INTERRUPTS =====
void IRAM_ATTR handleLeft() {
  ticksLeft++;
}

void IRAM_ATTR handleRight() {
  ticksRight++;
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(ENC_LEFT, INPUT_PULLUP);
  pinMode(ENC_RIGHT, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_LEFT), handleLeft, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_RIGHT), handleRight, RISING);
}

// ===== ROTATION =====
void rotation(int speed, int duration) {

  ticksLeft = 0;
  ticksRight = 0;

  // gauche avance
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  // droite recule
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  unsigned long start = millis();

  while (millis() - start < duration) {
    Serial.print("ROT L:");
    Serial.print(ticksLeft);
    Serial.print(" R:");
    Serial.println(ticksRight);
    delay(200);
  }

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  Serial.println("STOP ROTATION\n");
}

// ===== RETOUR =====
void retour(int speed, int duration) {

  ticksLeft = 0;
  ticksRight = 0;

  // inverse
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, speed);
  analogWrite(ENB, speed);

  unsigned long start = millis();

  while (millis() - start < duration) {
    Serial.print("RET L:");
    Serial.print(ticksLeft);
    Serial.print(" R:");
    Serial.println(ticksRight);
    delay(200);
  }

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  Serial.println("STOP RETOUR\n");
}

// ===== LOOP =====
void loop() {

  rotation(500, 2000);  // rotation ~90° (à ajuster)
  delay(2000);

  retour(500, 2000);    // retour

  while(true);
}