/*
 * PetFeeder - Arduino Nano ESP32 Version
 *
 * Hardware: Arduino Nano ESP32
 * Features: Servo-based food dispensing with manual controls
 *
 * Pin Connections:
 * - Servo Motor: D9 (GPIO9)
 * - Dispense Button: D5 (GPIO5) - with internal pull-up
 * - Plus Button: D7 (GPIO7) - with internal pull-up
 * - Minus Button: D6 (GPIO6) - with internal pull-up
 * - Status LED: D13 (built-in LED)
 */

#include <ESP32Servo.h>

// Time definitions
#define second 1000
#define minute 60000
#define hour 3600000

// Servo configuration
Servo servo;
const int servoPin = 9;  // D9 on Nano ESP32

// Button pins (with internal pull-up resistors)
const int buttonDispensePin = 5;  // D5 - Manual dispense
const int buttonMinusPin = 6;     // D6 - Decrease serving
const int buttonPlusPin = 7;      // D7 - Increase serving

// Servo timing parameters
const int minMoveTime = 130;      // Minimum movement time (ms)
const int minServing = 300;       // Minimum serving time (ms)
const int ledPin = 13;            // Built-in LED (D13)

// Adjustable parameters
int servingTime = 1400;           // Default serving time (~14g)
int servingDelta = 150;           // Adjustment increment
int jerkPeriod = 700;             // Anti-clog jerk period
unsigned long lastFeeding = 0;    // Last feeding timestamp

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);  // Higher baud rate for ESP32
    Serial.println("\n========================================");
    Serial.println("PetFeeder - Arduino Nano ESP32");
    Serial.println("========================================");

    // Configure LED
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);

    // Configure buttons with internal pull-up resistors
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);

    // Allow ESP32Servo to allocate timers
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // Startup feedback
    buzz();

    Serial.println("Setup complete!");
    Serial.println("----------------------------------------");
    Serial.println("Controls:");
    Serial.println("- D5: Manual Dispense");
    Serial.println("- D7: Increase Serving (hold 1 sec)");
    Serial.println("- D6: Decrease Serving (hold 1 sec)");
    Serial.println("----------------------------------------");
    Serial.print("Current serving time: ");
    Serial.print(servingTime);
    Serial.println(" ms");
    Serial.println("Ready for operation.\n");
}

void loop()
{
    // Check for manual dispense button
    int dispenseVal = digitalRead(buttonDispensePin);
    if (dispenseVal == LOW) {
        Serial.println("\n*** Manual dispense button pressed ***");
        digitalWrite(ledPin, HIGH);  // LED on during dispense
        dispense(servingTime);
        digitalWrite(ledPin, LOW);
        delay(500);  // Debounce delay
    }

    // Check for plus button (increase serving size)
    int plusVal = digitalRead(buttonPlusPin);
    if (plusVal == LOW) {
        delay(1000);  // Wait 1 second
        if (digitalRead(buttonPlusPin) == LOW) {  // Still pressed?
            servingTime += servingDelta;
            Serial.print(">>> Serving time INCREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);  // Debounce delay
        }
    }

    // Check for minus button (decrease serving size)
    int minusVal = digitalRead(buttonMinusPin);
    if (minusVal == LOW) {
        delay(1000);  // Wait 1 second
        if (digitalRead(buttonMinusPin) == LOW) {  // Still pressed?
            servingTime -= servingDelta;
            servingTime = servingTime < minServing ? minServing : servingTime;
            Serial.print("<<< Serving time DECREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);  // Debounce delay
        }
    }

    // Auto-dispense every 12 hours
    if (millis() - lastFeeding > 12 * hour) {
        Serial.println("\n*** 12-hour auto-dispense triggered ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        digitalWrite(ledPin, LOW);
    }

    delay(10);  // Small delay to prevent excessive CPU usage
}

/**
 * Main dispensing function
 * Uses pulsed motion with jerks to prevent food clogs
 */
void dispense(int dispenseTime)
{
    lastFeeding = millis();

    Serial.println("========================================");
    Serial.print("DISPENSING - Total time: ");
    Serial.print(dispenseTime);
    Serial.println(" ms");
    Serial.println("----------------------------------------");

    servo.attach(servoPin);
    int pulseCount = 0;

    // Dispense in pulses with anti-clog jerks
    for (; dispenseTime > 0; dispenseTime -= jerkPeriod) {
        pulseCount++;
        int stepTime = (dispenseTime >= jerkPeriod) ? jerkPeriod : dispenseTime;

        Serial.print("Pulse #");
        Serial.print(pulseCount);
        Serial.print(": Running servo for ");
        Serial.print(stepTime);
        Serial.println(" ms");

        servo.write(100);  // Rotate servo
        delay(stepTime);
        jerk();  // Anti-clog wiggle
    }

    stop();

    Serial.println("----------------------------------------");
    Serial.println("Dispense complete!");
    Serial.println("========================================\n");
}

/**
 * Jerk motion to prevent food from clogging
 * Quick back-and-forth movement
 */
void jerk()
{
    servo.write(0);
    delay(minMoveTime);
    servo.write(180);
    delay(minMoveTime);
}

/**
 * Stop servo and detach to prevent buzzing
 */
void stop()
{
    servo.write(90);  // Neutral position
    delay(100);
    servo.detach();   // Detach to save power and prevent noise
}

/**
 * Buzz feedback for user interactions
 * Quick wiggle pattern for audio/visual confirmation
 */
void buzz()
{
    servo.attach(servoPin);
    servo.write(0);
    delay(50);
    jerk();
    jerk();
    stop();
}
