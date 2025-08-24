// Blynk credentials
#define BLYNK_TEMPLATE_ID "TMPL3nqkfRh8W"
#define BLYNK_TEMPLATE_NAME "SmartGarage"
#define BLYNK_AUTH_TOKEN "5i-6WSejZRFtvs5oAgATaQotifGFo9p1"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <AccelStepper.h>
#include <NewPing.h>



// WiFi credentials
char ssid[] = "@Rocky";
char pass[] = "@rocky890";

// Blynk virtual pin
#define VPIN_BUTTON V1

// Stepper Motor Pins
#define IN1 14
#define IN2 27
#define IN3 26
#define IN4 25

// Ultrasonic Sensor Pins
#define TRIG_PIN 5
#define ECHO_PIN 18
#define MAX_DISTANCE 200

// LED Pins for red and green
#define RED_LED 4
#define GREEN_LED 2

NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);
AccelStepper stepper(AccelStepper::HALF4WIRE, IN1, IN3, IN2, IN4);

bool doorOpen = false;
bool carInside = false;

void setup() {
  Serial.begin(115200);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  stepper.setMaxSpeed(500);
  stepper.setAcceleration(200);

  delay(2000);  // Sensor settle
  updateCarStatus();
  updateLEDStatus();
}

// Manual control via Blynk
BLYNK_WRITE(VPIN_BUTTON) {
  int btnState = param.asInt();
  if (btnState == 1) {
    toggleGarageDoor();
  }
}

void loop() {
  Blynk.run();
  checkVehicle(); // auto detect
}

// Toggle garage door based on state
void toggleGarageDoor() {
  if (doorOpen) {
    closeDoor();
  } else {
    if (carInside) {
      Serial.println("Warning: Car already inside, but opening door manually.");
    }
    openDoor();  // Still allow opening
  }
}


// Open garage door
void openDoor() {
  Serial.println("Opening door...");
  stepper.moveTo(2048);  // 1 full revolution
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }
  doorOpen = true;
}

// Close garage door
void closeDoor() {
  Serial.println("Closing door...");
  stepper.moveTo(0);
  while (stepper.distanceToGo() != 0) {
    stepper.run();
  }
  doorOpen = false;
  delay(1000); // Let sensor settle
  updateCarStatus();
  updateLEDStatus();
}

// Automatically check and open if vehicle is approaching
void checkVehicle() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck >= 1000) {
    lastCheck = millis();

    int distance = sonar.ping_cm();
    if (distance > 0 && distance < 20 && !carInside && !doorOpen) {
      Serial.println("Automatic open: Vehicle approaching.");
      openDoor();
    }
  }
}

// Detect car inside based on ultrasonic distance
void updateCarStatus() {
  int distance = sonar.ping_cm();
  if (distance > 0 && distance < 20) {
    carInside = true;
    Serial.println("Car detected inside.");
  } else {
    carInside = false;
    Serial.println("No car detected.");
  }
}

// LED Status: Red = Car inside, Green = Empty
void updateLEDStatus() {
  if (carInside) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
  } else {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
  }
}