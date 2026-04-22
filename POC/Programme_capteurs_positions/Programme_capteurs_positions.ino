#define TRIG_F D1
#define ECHO_F D2

#define TRIG_L D5
#define ECHO_L D6

#define TRIG_R D7
#define ECHO_R D8

long readDistance(int trigPin, int echoPin) {
  // Envoi du signal
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Lecture du retour
  long duration = pulseIn(echoPin, HIGH, 30000); // timeout 30ms

  if (duration == 0) return -1; // pas de signal

  long distance = duration * 0.034 / 2;
  return distance;
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_F, OUTPUT);
  pinMode(ECHO_F, INPUT);

  pinMode(TRIG_L, OUTPUT);
  pinMode(ECHO_L, INPUT);

  pinMode(TRIG_R, OUTPUT);
  pinMode(ECHO_R, INPUT);

  Serial.println("System ready");
}

void loop() {
  long front = readDistance(TRIG_F, ECHO_F);
  delay(60);

  long left = readDistance(TRIG_L, ECHO_L);
  delay(60);

  long right = readDistance(TRIG_R, ECHO_R);
  delay(60);

  // Affichage propre
  Serial.print("Front: ");
  Serial.print(front);
  Serial.print(" cm | Left: ");
  Serial.print(left);
  Serial.print(" cm | Right: ");
  Serial.print(right);
  Serial.println(" cm");

  delay(200);
}