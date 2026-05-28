// ===== SENSOR + LED =====
int sensorPins[3] = {A2, A3, A4}; // FL, FR, REAR
int ledPins[3]    = {2, 3, 4};

int baseline[3];
int threshold = 80;

// ===== CENTER OPPONENT SENSOR =====
int opponentSensor = 7;

// ===== RELAY =====
int relayPin = 19;

// ===== ULTRASONIC SENSORS =====
int trigLeft = 13;
int echoLeft = 12;

int trigRight = A1;
int echoRight = A0;

// ===== DISTANCE SETTINGS =====
int detectDistance = 15;

// ===== MOTOR PINS =====
int ENA = 5;
int ENB = 6;

int IN1 = 8;
int IN2 = 9;
int IN3 = 10;
int IN4 = 11;

// ===== SPEED =====
int speedForward = 120;
int speedTurn = 120;
int speedReverse = 120;
int speedAttack = 255;

// ===== MOTOR FUNCTIONS =====
void setMotor(int leftSpeed, int rightSpeed, bool leftForward, bool rightForward) {

  digitalWrite(IN1, leftForward ? HIGH : LOW);
  digitalWrite(IN2, leftForward ? LOW : HIGH);

  digitalWrite(IN3, rightForward ? HIGH : LOW);
  digitalWrite(IN4, rightForward ? LOW : HIGH);

  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
}

void forward() {

  setMotor(speedForward, speedForward, true, true);
}

void reverse() {

  setMotor(speedReverse, speedReverse, false, false);
}

void turnLeft() {

  setMotor(speedTurn, speedTurn, false, true);
}

void turnRight() {

  setMotor(speedTurn, speedTurn, true, false);
}

void attack() {

  // RELAY ON ONLY DURING ATTACK
  digitalWrite(relayPin, LOW);

  setMotor(speedAttack, speedAttack, true, true);
}


// ===== ULTRASONIC FUNCTION =====
int readDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 20000);

  if (duration == 0) {
    return 999;
  }

  int distance = duration * 0.034 / 2;

  return distance;
}

// ===== SETUP =====
void setup() {

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(opponentSensor, INPUT);

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH);

  // Ultrasonic pins
  pinMode(trigLeft, OUTPUT);
  pinMode(echoLeft, INPUT);

  pinMode(trigRight, OUTPUT);
  pinMode(echoRight, INPUT);

  for (int i = 0; i < 3; i++) {

    pinMode(ledPins[i], OUTPUT);
  }

  // ===== AUTO CALIBRATION =====
  for (int i = 0; i < 3; i++) {

    long sum = 0;
    int count = 0;

    unsigned long start = millis();

    bool ledState = false;
    unsigned long blinkTimer = millis();

    while (millis() - start < 1200) {

      sum += analogRead(sensorPins[i]);
      count++;

      // ===== LED BLINK during calibration =====
      if (millis() - blinkTimer >= 100) {

        blinkTimer = millis();
        ledState = !ledState;

        digitalWrite(ledPins[i], ledState);
      }

      delay(5);
    }

    // turn LED OFF after calibration
    digitalWrite(ledPins[i], LOW);

    baseline[i] = sum / count;
  }
}

// ===== LOOP =====
void loop() {

  bool edge[3];

  for (int i = 0; i < 3; i++) {

    int val = analogRead(sensorPins[i]);
    int diff = abs(val - baseline[i]);

    edge[i] = (diff > threshold);

    digitalWrite(ledPins[i], edge[i] ? HIGH : LOW);
  }

  bool FL = edge[0];
  bool FR = edge[1];
  bool REAR = edge[2];

  // ===== CENTER IR =====
  bool opponentDetected = (digitalRead(opponentSensor) == LOW);

  // ===== ULTRASONIC =====
  int distLeft = readDistance(trigLeft, echoLeft);
  int distRight = readDistance(trigRight, echoRight);

  bool leftClose =
    (distLeft > 0 && distLeft < detectDistance);

  bool rightClose =
    (distRight > 0 && distRight < detectDistance);

  // ===== DEFAULT RELAY OFF =====
  digitalWrite(relayPin, HIGH);

  // ===== EDGE PRIORITY =====
  if (FL && FR) {

    reverse();
    delay(300);

    turnRight();
    delay(400);
  }

  else if (FL) {

    reverse();
    delay(300);

    turnRight();
    delay(400);
  }

  else if (FR) {

    reverse();
    delay(300);

    turnLeft();
    delay(400);
  }

  else if (REAR) {

    attack();
    delay(200);
  }

  // ===== CENTER LOCK → ATTACK =====
  else if (opponentDetected) {

    attack();
  }

  // ===== ULTRASONIC TRACKING =====
  else if (leftClose && !rightClose) {

    turnLeft();

    while (digitalRead(opponentSensor) != LOW) {

      int valFL = abs(analogRead(sensorPins[0]) - baseline[0]);
      int valFR = abs(analogRead(sensorPins[1]) - baseline[1]);

      if (valFL > threshold || valFR > threshold) {

        break;
      }
    }
  }

  else if (rightClose && !leftClose) {

    turnRight();

    while (digitalRead(opponentSensor) != LOW) {

      int valFL = abs(analogRead(sensorPins[0]) - baseline[0]);
      int valFR = abs(analogRead(sensorPins[1]) - baseline[1]);

      if (valFL > threshold || valFR > threshold) {

        break;
      }
    }
  }

  // ===== BOTH SEE SOMETHING =====
  else if (leftClose && rightClose) {

    if (distLeft < distRight) {

      turnLeft();
    }
    else {

      turnRight();
    }
  }

  // ===== SEARCH MODE =====
  else {

    forward();
  }
}
