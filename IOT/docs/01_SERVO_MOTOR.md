# IOT - Servo Motor

## Code Walkthrough

### Constants and setup

```
#define second 1000 
#define minute 60000 
#define hour 3600000
```

- Just convenience defines for time calculations in milliseconds.

```
Servo servo;
const int servoPin = 9;
const int buttonDispensePin = 7;
const int buttonMinusPin = 6;
const int buttonPlusPin = 8;
const int minMoveTime = 130;
const int minServing = 300;
const int ledPin = 13;
int servingTime = 1400; 
int servingDelta = 150;
int jerkPeriod = 700;
unsigned long lastFeeding=0;
```

- `servoPin` → Servo signal output.
- `buttonDispensePin` → Manual dispense button.
- `buttonMinusPin` / `buttonPlusPin` → Buttons to adjust serving size.
- `servingTime` → How long the servo runs (≈ amount dispensed).
- `servingDelta` → Increment/decrement when adjusting serving size.
- `jerkPeriod` → Splits the movement into bursts with "jerks" (prevents clogs).
- `lastFeeding` → Stores last feeding timestamp for auto-feeding.

---

### `setup()`

```
void setup ()
{
    Serial.begin(57600);
    pinMode(ledPin, OUTPUT);
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);
    buzz();
}
```

- Sets up serial, buttons (with internal pull-ups), LED.
- Calls `buzz()` as a startup indicator (servo wiggles a bit).

---

### `loop()`

```
void loop () 
{
  int dispenseVal = digitalRead(buttonDispensePin);
  if(dispenseVal == LOW)
    dispense(servingTime);
```

- If **dispense button** pressed → dispense food.

```
  int plusVal = digitalRead(buttonPlusPin);
  if(plusVal == LOW){
    delay(1000);
    int plusVal = digitalRead(buttonPlusPin);
    if(plusVal == LOW){
      servingTime+=servingDelta;
      buzz();
    }    
  }
```

- If **plus button** is held for 1 sec → increase serving size.

```
  int minusVal = digitalRead(buttonMinusPin);
  if(minusVal == LOW){
    delay(1000);
    int minusVal = digitalRead(buttonMinusPin);
    if(minusVal == LOW){
      servingTime-=servingDelta;
      servingTime = servingTime<minServing?minServing:servingTime;
      buzz();
    }    
  }
```

- If **minus button** is held for 1 sec → decrease serving size (but not below `minServing`).

```
  if(millis() - lastFeeding>12*hour)
    dispense(servingTime);
  delay(10);
}
```

- If 12 hours have passed since the last feeding → auto-dispense.

---

### Dispensing Logic

```
void dispense(int dispenseTime)
{
  lastFeeding = millis();
  servo.attach(servoPin);
  for(;dispenseTime>0;dispenseTime-=jerkPeriod){
    servo.write(100); // rotate
    delay(dispenseTime>=jerkPeriod ? jerkPeriod : dispenseTime%1000);
    jerk(); // wiggle
  }
  stop();
}
```

- Attaches servo.
- Runs it for bursts (`jerkPeriod`) until `dispenseTime` is used up.
- Each burst is followed by a **jerk** to help food drop.
- Finally stops servo.

---

### `jerk()`

```
void jerk()
{
  servo.write(0);
  delay(minMoveTime);
  servo.write(180);
  delay(minMoveTime);
}
```

- A quick wiggle left-right to shake food loose.

---

### `stop()`

```
void stop()
{
  servo.write(90); // neutral (stop)
  delay(100);
  servo.detach();  // no buzzing
}
```

- Stops the servo and detaches it.

---

### `buzz()`

```
void buzz()
{
  servo.attach(servoPin);
  servo.write(0);
  delay(50);
  jerk();
  jerk();
  stop();
}
```

- A little servo wiggle (like a "buzz") for feedback when adjusting serving size or on startup.

---

## What the code does

1. At startup, servo buzzes as a test.
2. Press **dispense button** → servo spins + jerks until servingTime is reached.
3. Hold **+ button** → increase serving size by `servingDelta` (150 ms).
4. Hold **– button** → decrease serving size (minimum = 300 ms).
5. If **12 hours pass**, auto-dispense.
6. Servo always detaches when idle → no buzzing.
