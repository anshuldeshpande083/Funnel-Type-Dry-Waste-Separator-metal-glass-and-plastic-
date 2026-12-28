
#include <Servo.h>

// ==========================================
//             PIN DEFINITIONS
// ==========================================

#define INDUCTIVE_SENSOR 2
#define CAPACITIVE_SENSOR 4

#define GATE_SERVO_PIN 9
#define DISC_SERVO_PIN 10

#define TRIG_PIN 6
#define ECHO_PIN 7


// ==========================================
//              SERVO OBJECTS
// ==========================================

Servo gateServo;
Servo discServo;


// ==========================================
//             SERVO POSITIONS
// ==========================================

const int GATE_CLOSED = 0;
const int GATE_OPEN = 120;

const int METAL_POSITION = 0;
const int GLASS_POSITION = 90;
const int PLASTIC_POSITION = 180;


// Last commanded position of disc
int currentDiscPosition = METAL_POSITION;


// ==========================================
//                  DELAYS
// ==========================================

const unsigned long SAMPLE_SETTLE_DELAY = 500;

const int DISC_STEP_DELAY = 20;

const unsigned long DISC_SETTLE_DELAY = 700;

const unsigned long GATE_OPEN_DELAY = 2000;
const unsigned long GATE_CLOSE_DELAY = 1000;

const unsigned long ULTRASONIC_INTERVAL = 100;
const unsigned long CLEAR_CONFIRM_DELAY = 1500;


// ==========================================
//          ULTRASONIC SETTINGS
// ==========================================

const float DETECTION_DISTANCE = 10.0;
const int REQUIRED_DETECTIONS = 2;


// ==========================================
//              SYSTEM VARIABLES
// ==========================================

bool systemBusy = false;

unsigned long lastUltrasonicRead = 0;


// ==========================================
//                SETUP
// ==========================================

void setup() {

  Serial.begin(9600);

  pinMode(INDUCTIVE_SENSOR, INPUT_PULLUP);
  pinMode(CAPACITIVE_SENSOR, INPUT_PULLUP);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  // Attach servos
  gateServo.attach(GATE_SERVO_PIN);
  discServo.attach(DISC_SERVO_PIN);

  // Initial positions
  gateServo.write(GATE_CLOSED);

  currentDiscPosition = METAL_POSITION;
  discServo.write(METAL_POSITION);

  delay(1500);

  Serial.println("================================");
  Serial.println("       DRY WASTE SORTER");
  Serial.println("================================");

  Serial.println("System Initialized!");
  Serial.println("Gate: CLOSED");
  Serial.println("Disc: METAL POSITION");
  Serial.println("Waiting for sample...");

  Serial.println("================================");

}


// ==========================================
//          ULTRASONIC DISTANCE
// ==========================================

float getDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 999;
  }

  return duration * 0.0343 / 2;

}


// ==========================================
//           SAMPLE DETECTION
// ==========================================

bool detectSample() {

  static int detectionCount = 0;

  if (millis() - lastUltrasonicRead < ULTRASONIC_INTERVAL) {
    return false;
  }

  lastUltrasonicRead = millis();

  float distance = getDistance();

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance >= 2 && distance <= DETECTION_DISTANCE) {

    detectionCount++;

  }
  else {

    detectionCount = 0;

  }

  if (detectionCount >= REQUIRED_DETECTIONS) {

    detectionCount = 0;

    return true;

  }

  return false;

}


// ==========================================
//          MATERIAL IDENTIFICATION
// ==========================================

String detectMaterial() {

  int inductiveValue = digitalRead(INDUCTIVE_SENSOR);
  int capacitiveValue = digitalRead(CAPACITIVE_SENSOR);

  Serial.println();
  Serial.println("Sensor readings:");

  Serial.print("Inductive: ");
  Serial.println(inductiveValue);

  Serial.print("Capacitive: ");
  Serial.println(capacitiveValue);


  if (inductiveValue == LOW) {

    return "METAL";

  }

  else if (capacitiveValue == LOW) {

    return "GLASS";

  }

  else {

    return "PLASTIC";

  }

}


// ==========================================
//          SMOOTH DISC MOVEMENT
// ==========================================

void smoothDiscMove(int targetPosition) {

  Serial.println();
  Serial.println("================================");
  Serial.println("       DISC MOVEMENT");
  Serial.println("================================");

  Serial.print("Previous position: ");
  Serial.println(currentDiscPosition);

  Serial.print("Target position: ");
  Serial.println(targetPosition);


  // Check if movement is necessary

  if (currentDiscPosition == targetPosition) {

    Serial.println("Disc already at target.");

    discServo.write(targetPosition);

    delay(DISC_SETTLE_DELAY);

    return;

  }


  // Determine direction

  int direction;

  if (targetPosition > currentDiscPosition) {

    direction = 1;

  }
  else {

    direction = -1;

  }


  // Gradually move the servo

  int position = currentDiscPosition;

  while (position != targetPosition) {

    position += direction;

    discServo.write(position);

    delay(DISC_STEP_DELAY);

  }


  // Send final target command explicitly

  discServo.write(targetPosition);

  // Update tracked position

  currentDiscPosition = targetPosition;


  Serial.print("Disc commanded to: ");
  Serial.println(targetPosition);

  Serial.println("Waiting for mechanical settling...");

  delay(DISC_SETTLE_DELAY);

  Serial.println("DISC ALIGNMENT COMPLETED!");

  Serial.println("================================");

}


// ==========================================
//           ROTATING DISC CONTROL
// ==========================================

void rotateDisc(String material) {

  int targetPosition;

  if (material == "METAL") {

    Serial.println("Material: METAL");

    targetPosition = METAL_POSITION;

  }

  else if (material == "GLASS") {

    Serial.println("Material: GLASS");

    targetPosition = GLASS_POSITION;

  }

  else {

    Serial.println("Material: PLASTIC");

    targetPosition = PLASTIC_POSITION;

  }


  smoothDiscMove(targetPosition);

}


// ==========================================
//             SORTING PROCESS
// ==========================================

void sortSample() {

  systemBusy = true;

  Serial.println();
  Serial.println("################################");
  Serial.println("         SAMPLE DETECTED");
  Serial.println("################################");


  // STEP 1: Sample settling

  Serial.println("Waiting for sample...");

  delay(SAMPLE_SETTLE_DELAY);


  // STEP 2: Identify material

  Serial.println("Identifying material...");

  String material = detectMaterial();

  Serial.print("Detected: ");
  Serial.println(material);


  // STEP 3: Rotate disc

  Serial.println();
  Serial.println("Starting disc alignment...");

  rotateDisc(material);


  // STEP 4: Open gate AFTER disc alignment

  Serial.println();
  Serial.println("Disc alignment completed.");
  Serial.println("Opening gate...");

  gateServo.write(GATE_OPEN);

  delay(GATE_OPEN_DELAY);


  // STEP 5: Close gate

  Serial.println("Closing gate...");

  gateServo.write(GATE_CLOSED);

  delay(GATE_CLOSE_DELAY);


  // STEP 6: Sorting completed

  Serial.println();
  Serial.println("################################");
  Serial.println("       SORTING COMPLETED");
  Serial.println("################################");

  systemBusy = false;

}


// ==========================================
//       WAIT FOR NEXT SAMPLE REMOVAL
// ==========================================

void waitForSampleRemoval() {

  Serial.println("Waiting for sample removal...");

  unsigned long clearStartTime = 0;

  while (true) {

    float distance = getDistance();

    if (distance > DETECTION_DISTANCE) {

      if (clearStartTime == 0) {

        clearStartTime = millis();

      }

      if (millis() - clearStartTime >= CLEAR_CONFIRM_DELAY) {

        Serial.println("Funnel clear!");

        Serial.println("Ready for next sample.");

        return;

      }

    }

    else {

      clearStartTime = 0;

    }

    delay(100);

  }

}


// ==========================================
//               MAIN LOOP
// ==========================================

void loop() {

  if (!systemBusy) {

    if (detectSample()) {

      sortSample();

      waitForSampleRemoval();

    }

  }

}
