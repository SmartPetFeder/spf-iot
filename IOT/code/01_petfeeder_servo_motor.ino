#include <ESP32Servo.h>

#define second 1000
#define minute 60000
#define hour 3600000

Servo servo;
const int servoPin = 9;
const int buttonDispensePin = 5;
const int buttonMinusPin = 3;
const int buttonPlusPin = 7;
const int minMoveTime = 130;
const int minServing = 300;
const int ledPin = 13;
int servingTime = 1400; // 1000 – 9g, 2000 – 18g, etc.
int servingDelta = 150;
int jerkPeriod = 700;
unsigned long lastFeeding = 0;

void setup ()
{
    Serial.begin(57600);
    Serial.println("Dispenser starting...");

    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);

    buzz();
    Serial.println("Setup complete.");
}

void loop () 
{
  int dispenseVal = digitalRead(buttonDispensePin);
  if(dispenseVal == LOW) {
    Serial.println("Manual dispense button pressed.");
    dispense(servingTime);
  }

  int plusVal = digitalRead(buttonPlusPin);
  if(plusVal == LOW){
    delay(1000);
    if(digitalRead(buttonPlusPin) == LOW){
      servingTime += servingDelta;
      Serial.print("Serving time increased to: ");
      Serial.println(servingTime);
      buzz();
    }    
  }

  int minusVal = digitalRead(buttonMinusPin);
  if(minusVal == LOW){
    delay(1000);
    if(digitalRead(buttonMinusPin) == LOW){
      servingTime -= servingDelta;
      servingTime = servingTime < minServing ? minServing : servingTime;
      Serial.print("Serving time decreased to: ");
      Serial.println(servingTime);
      buzz();
    }    
  }

  if(millis() - lastFeeding > 12 * hour) {
    Serial.println("12 hours passed. Auto dispensing...");
    dispense(servingTime);
  }

  delay(10);
}

#define countof(a) (sizeof(a) / sizeof(a[0]))

void dispense(int dispenseTime)
{
  lastFeeding = millis();
  Serial.print("Dispensing for time: ");
  Serial.println(dispenseTime);

  servo.attach(servoPin);
  for(; dispenseTime > 0; dispenseTime -= jerkPeriod) {
    servo.write(100);
    int stepTime = (dispenseTime >= jerkPeriod ? jerkPeriod : dispenseTime % 1000);
    Serial.print("Servo running for: ");
    Serial.print(stepTime);
    Serial.println(" ms");

    delay(stepTime);
    jerk();
  }
  stop();
  Serial.println("Dispense complete.");
}

void jerk()
{
  Serial.println("Performing jerk motion.");
  servo.write(0);
  delay(minMoveTime);
  servo.write(180);
  delay(minMoveTime);
}

void stop()
{
  Serial.println("Stopping servo.");
  servo.write(90);
  delay(100);
  servo.detach();
}

void buzz()
{
  Serial.println("Buzz feedback start.");
  servo.attach(servoPin);
  servo.write(0);
  delay(50);
  jerk();
  jerk();
  stop();
  Serial.println("Buzz feedback end.");
}
