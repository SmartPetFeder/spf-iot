# Arduino Nano ESP32 - PetFeeder Setup Guide

## Hardware Requirements

- **Microcontroller**: Arduino Nano ESP32
- **Servo Motor**: Standard 5V servo (SG90 or similar)
- **Power Supply**: 5V 2A USB-C or external power adapter
- **Buttons**: 3x momentary push buttons
- **Optional**: External 5V power supply for servo (recommended for stability)

## Pin Connections

### Wiring Diagram

```
Arduino Nano ESP32          Component
═══════════════════════════════════════════════════
D9  (GPIO9)        ────►    Servo Signal (Yellow/White)
GND                ────►    Servo Ground (Brown/Black)
5V                 ────►    Servo Power  (Red)

D5  (GPIO5)        ────►    Dispense Button (one side)
D6  (GPIO6)        ────►    Minus Button (one side)
D7  (GPIO7)        ────►    Plus Button (one side)
GND                ────►    All Buttons (other side)

D13 (Built-in LED) ────►    Status indicator (built-in)
```

### Detailed Pin Map

| Pin  | GPIO | Function          | Connection                    |
|------|------|-------------------|-------------------------------|
| D9   | 9    | Servo Signal      | Servo motor signal wire       |
| D5   | 5    | Dispense Button   | Button input (pull-up)        |
| D6   | 6    | Minus Button      | Button input (pull-up)        |
| D7   | 7    | Plus Button       | Button input (pull-up)        |
| D13  | 13   | Status LED        | Built-in LED indicator        |
| GND  | -    | Ground            | Common ground for all         |
| 5V   | -    | Power             | Servo power (use external!)   |

## Power Considerations

### ⚠️ IMPORTANT: Servo Power Requirements

**DO NOT** power the servo directly from the Nano ESP32's 5V pin if:
- Using a large servo (torque > 2kg/cm)
- Running for extended periods
- Multiple servos

**RECOMMENDED SETUP:**
1. Use an external 5V power supply (2A minimum)
2. Connect servo power to external supply
3. Connect grounds together (ESP32 GND + External GND)
4. Connect servo signal to D9 on Nano ESP32

```
External 5V PSU
    │
    ├─► Servo VCC (Red wire)
    └─► ESP32 5V (optional - for powering the board)

Common Ground
    ├─► Servo GND (Brown/Black wire)
    ├─► ESP32 GND
    └─► External PSU GND
```

## Button Wiring

The code uses **internal pull-up resistors**, so you only need simple push buttons:

```
      Button
ESP32 ──┤  ├── GND
        └──┘

Active when pressed (reads LOW)
```

No external resistors needed!

## Software Setup

### 1. Install Arduino IDE

Download from: https://www.arduino.cc/en/software

### 2. Install ESP32 Board Support

1. Open Arduino IDE
2. Go to **File > Preferences**
3. Add to "Additional Board Manager URLs":
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Go to **Tools > Board > Boards Manager**
5. Search for "esp32"
6. Install "esp32" by Espressif Systems (latest version)

### 3. Install Required Libraries

Go to **Sketch > Include Library > Manage Libraries**, then install:

- **ESP32Servo** by Kevin Harrington (version 0.13.0 or newer)

### 4. Board Configuration

1. Connect your Nano ESP32 via USB-C
2. Select **Tools > Board > esp32 > Arduino Nano ESP32**
3. Select correct **Port** (usually /dev/ttyACM0 on Linux or COM port on Windows)
4. Set **Upload Speed** to 115200

### 5. Upload the Code

1. Open `petfeeder_nano_esp32.ino`
2. Click **Upload** button (→)
3. Wait for compilation and upload
4. Open **Serial Monitor** (Tools > Serial Monitor)
5. Set baud rate to **115200**

## Testing Your Setup

### Step 1: Power-On Test

After uploading, you should see in Serial Monitor:

```
========================================
PetFeeder - Arduino Nano ESP32
========================================
Buzz feedback start.
Performing jerk motion.
Performing jerk motion.
Stopping servo.
Buzz feedback end.
Setup complete!
```

The servo should "buzz" (quick wiggle) on startup.

### Step 2: Manual Dispense Test

1. Press the **dispense button (D5)**
2. Servo should rotate in pulses with jerking motions
3. Serial monitor shows detailed output
4. LED should light up during dispensing

### Step 3: Serving Adjustment Test

**Increase serving:**
1. Press and HOLD **Plus button (D7)** for 1 second
2. Release
3. Servo should buzz
4. Serial monitor shows increased value

**Decrease serving:**
1. Press and HOLD **Minus button (D6)** for 1 second
2. Release
3. Servo should buzz
4. Serial monitor shows decreased value

### Step 4: Auto-Dispense Test (Optional)

The code will auto-dispense every 12 hours. To test faster:

Modify line 66 in the code:
```cpp
// Change from:
if (millis() - lastFeeding > 12 * hour) {

// To (for 1-minute test):
if (millis() - lastFeeding > 1 * minute) {
```

## Troubleshooting

### Servo Not Moving

**Symptoms:** Servo doesn't respond or jitters

**Solutions:**
1. ✅ Check power supply (use external 5V 2A minimum)
2. ✅ Verify all GNDs are connected together
3. ✅ Test servo with Arduino Servo example first
4. ✅ Check D9 connection
5. ✅ Try different GPIO pin (update code accordingly)

### Buttons Not Working

**Symptoms:** Pressing buttons has no effect

**Solutions:**
1. ✅ Verify button wiring (one side to GPIO, other to GND)
2. ✅ Check Serial Monitor for debug output
3. ✅ Test with multimeter in continuity mode
4. ✅ Ensure buttons are normally-open (NO) type

### Serial Monitor Shows Gibberish

**Solutions:**
1. ✅ Set baud rate to 115200
2. ✅ Check USB cable quality
3. ✅ Try different USB port

### ESP32 Keeps Resetting

**Symptoms:** Continuous reboot loop

**Solutions:**
1. ✅ Power supply insufficient - use 2A minimum
2. ✅ Servo drawing too much current - use external power
3. ✅ Check for short circuits
4. ✅ Remove servo and test code alone

## Next Steps

Once basic hardware is working:

1. ✅ **Add WiFi connectivity** - Connect to your network
2. ✅ **Implement MQTT** - Communicate with cloud/app
3. ✅ **Add scheduling** - Multiple feeding times per day
4. ✅ **Integrate sensors** - Food level monitoring
5. ✅ **OTA updates** - Remote firmware updates

## Code Parameters You Can Adjust

| Parameter       | Default | Description                        |
|-----------------|---------|-------------------------------------|
| `servingTime`   | 1400 ms | Duration servo runs (~14g food)    |
| `servingDelta`  | 150 ms  | Increment for +/- adjustments      |
| `jerkPeriod`    | 700 ms  | Pulse duration before jerk         |
| `minServing`    | 300 ms  | Minimum allowed serving time       |
| `minMoveTime`   | 130 ms  | Duration of jerk motion            |

### Calibrating Food Amount

To calibrate grams dispensed per millisecond:

1. Place a container on a scale
2. Dispense with known `servingTime` (e.g., 1000ms)
3. Weigh the food dispensed
4. Calculate: **grams per 1000ms**
5. Adjust `servingTime` to get desired portion size

Example:
- 1000ms = 10g of food
- For 25g portion: servingTime = 2500ms

## Safety Notes

⚠️ **Important Safety Tips:**

- Never leave running servo unattended for long periods
- Use proper external power supply for servo
- Ensure food container is stable and won't tip
- Keep away from water and moisture
- Monitor temperature - servos can get warm
- Regular cleaning to prevent food buildup

## Support

If you encounter issues:

1. Check Serial Monitor output for debug info
2. Verify all connections with multimeter
3. Test components individually
4. Check ESP32 board support is latest version
5. Review Arduino ESP32 community forums

---

**Last Updated:** 2025-11-13
**Hardware:** Arduino Nano ESP32
**Code Version:** v1.0 - Basic Servo Control
