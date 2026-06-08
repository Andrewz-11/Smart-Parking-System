#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo gate;

// IR Sensors as array
const int irPins[] = {2, 3, 4, 5, 6};
const int NUM_SLOTS = 5;

// LEDs + Buzzer
const int greenLED = 7;
const int redLED   = 8;
const int buzzer   = 9;

// Ultrasonic
const int trigPin = 10;
const int echoPin = 11;

// Servo
const int servoPin = 12;

// State tracking
int  lastAvailable   = -1;
bool lastGreenState  = false;
bool buzzerActive    = false;
unsigned long buzzerStart = 0;
const unsigned long BUZZER_DURATION = 1000;

void setup() {
  for (int i = 0; i < NUM_SLOTS; i++) pinMode(irPins[i], INPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(redLED,   OUTPUT);
  pinMode(buzzer,   OUTPUT);
  pinMode(trigPin,  OUTPUT);
  pinMode(echoPin,  INPUT);

  gate.attach(servoPin);
  gate.write(0);

  lcd.init();
  lcd.backlight();
  Serial.begin(9600);
}

int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long dur = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  return dur * 0.034 / 2;
}

void loop() {
  // Count available slots
  int available = 0;
  for (int i = 0; i < NUM_SLOTS; i++) {
    if (digitalRead(irPins[i]) == LOW) available++;
  }

  // Only update LCD when value changes
  if (available != lastAvailable) {
    lcd.setCursor(0, 0);
    lcd.print("Available:      ");
    lcd.setCursor(0, 1);
    lcd.print(available);
    lcd.print("   ");
    lastAvailable = available;
  }

  // Only write LEDs on state change
  bool wantGreen = (available > 0);
  if (wantGreen != lastGreenState) {
    digitalWrite(greenLED, wantGreen ? HIGH : LOW);
    digitalWrite(redLED,   wantGreen ? LOW  : HIGH);
    lastGreenState = wantGreen;
  }

  // Non-blocking buzzer off
  if (buzzerActive && millis() - buzzerStart >= BUZZER_DURATION) {
    digitalWrite(buzzer, LOW);
    buzzerActive = false;
  }

  // Ultrasonic + gate logic
  int distance = readDistance();
  if (distance > 0 && distance < 1000 && available > 0) {
    gate.write(90);
    if (!buzzerActive) {
      digitalWrite(buzzer, HIGH);
      buzzerStart  = millis();
      buzzerActive = true;
    }
  } else {
    gate.write(0);
  }

  delay(100); // reduced from 500ms → snappier response
}
