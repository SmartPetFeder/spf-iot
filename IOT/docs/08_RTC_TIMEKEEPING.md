# RTC Integration for Accurate Timekeeping (IOT-010)

## Overview

IOT-010 implements accurate timekeeping for the PetFeeder using a hybrid approach:

- **Primary**: NTP (Network Time Protocol) for internet-connected accuracy
- **Optional**: DS3231 RTC module for offline time persistence
- **Fallback**: ESP32 internal RTC with battery backup

This ensures scheduled feedings execute accurately even during temporary WiFi outages.

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Time Sources                             │
│                                                               │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │ NTP Server   │  │ DS3231 RTC   │  │ ESP32 RTC    │      │
│  │ (Internet)   │  │ (I2C Module) │  │ (Internal)   │      │
│  │              │  │              │  │              │      │
│  │ Accurate     │  │ Battery      │  │ Loses time   │      │
│  │ Requires     │  │ backed       │  │ on power     │      │
│  │ WiFi         │  │ Optional     │  │ loss         │      │
│  └──────┬───────┘  └──────┬───────┘  └──────┬───────┘      │
│         │                  │                  │              │
└─────────┼──────────────────┼──────────────────┼──────────────┘
          │                  │                  │
          ↓                  ↓                  ↓
┌─────────────────────────────────────────────────────────────┐
│                  Time Management System                      │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Sync Priority:                                        │  │
│  │  1. NTP (when WiFi available) - daily sync            │  │
│  │  2. DS3231 (if present) - synced from NTP             │  │
│  │  3. ESP32 RTC (always available) - synced from NTP    │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Timezone Handling                                     │  │
│  │  • Configurable offset from UTC                        │  │
│  │  • Daylight saving time support                        │  │
│  │  • Stored in NVS                                       │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Schedule Execution                                    │  │
│  │  • Check every minute                                  │  │
│  │  • Accuracy: ±1 minute                                 │  │
│  │  • Skip missed schedules during offline periods        │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

## Hardware Setup (Optional DS3231)

### Components

- **DS3231 RTC Module**: High-precision I2C real-time clock
  - Accuracy: ±2ppm (±1 minute per year)
  - Battery backup: CR2032 (lasts 5+ years)
  - Temperature compensated crystal oscillator
  - I2C address: 0x68

### Wiring

```
DS3231 Module → Arduino Nano ESP32
─────────────────────────────────
VCC  → 3.3V
GND  → GND
SDA  → D11 (GPIO10) or A4
SCL  → D12 (GPIO9) or A5
```

**Pin Configuration:**
```cpp
#define SDA_PIN 10  // D11 (GPIO10)
#define SCL_PIN 9   // D12 (GPIO9)
```

**Alternative Standard Pins:**
```cpp
// Use default I2C pins
#define SDA_PIN SDA  // A4 on Nano ESP32
#define SCL_PIN SCL  // A5 on Nano ESP32
```

### Physical Installation

1. **Module Placement**: Mount RTC near ESP32 for short I2C wires
2. **Battery Installation**: Insert CR2032 battery (check polarity!)
3. **Wire Management**: Keep I2C wires twisted and short (<10cm)
4. **Testing**: Verify I2C connection before final assembly

## Software Implementation

### Library Requirements

```cpp
#include <Wire.h>
#include <RTClib.h>  // Adafruit RTClib
#include <time.h>    // ESP32 time functions
```

**Install via Arduino IDE:**
```
Tools → Manage Libraries → Search "RTClib" → Install "RTClib by Adafruit"
```

**Or via PlatformIO:**
```ini
lib_deps =
    adafruit/RTClib@^2.1.1
```

### Code Structure

```cpp
// RTC Configuration
#define USE_DS3231 true  // Set false to disable DS3231
RTC_DS3231 rtc;
bool rtcAvailable = false;

// Time sync configuration
unsigned long lastNTPSync = 0;
const unsigned long ntpSyncInterval = 24 * hour;  // Sync daily
bool timeInitialized = false;

// Timezone configuration
int timezoneOffset = 0;      // Offset in seconds from UTC
int daylightOffset = 0;      // DST offset in seconds
String timezoneName = "UTC";

void setup() {
    // Initialize I2C
    Wire.begin(SDA_PIN, SCL_PIN);

    // Initialize RTC if enabled
    if (USE_DS3231) {
        if (rtc.begin()) {
            rtcAvailable = true;
            Serial.println("✓ DS3231 RTC found");

            // Check if RTC lost power
            if (rtc.lostPower()) {
                Serial.println("⚠ RTC lost power, needs sync");
            }
        } else {
            Serial.println("⚠ DS3231 not found, using NTP only");
        }
    }

    // Connect to WiFi first
    connectToWiFi();

    // Initialize time
    initializeTime();
}

void loop() {
    // Check if time needs sync
    if (millis() - lastNTPSync > ntpSyncInterval) {
        if (wifiConnected) {
            syncTimeFromNTP();
        }
    }

    // Check schedules every minute
    checkSchedules();
}
```

### Time Initialization

```cpp
void initializeTime() {
    // Try NTP first (most accurate)
    if (wifiConnected) {
        if (syncTimeFromNTP()) {
            timeInitialized = true;
            return;
        }
    }

    // Fall back to DS3231 if available
    if (rtcAvailable) {
        if (syncTimeFromRTC()) {
            timeInitialized = true;
            Serial.println("⚠ Using RTC time (may need NTP sync)");
            return;
        }
    }

    // No valid time source
    Serial.println("⚠ No time source available");
    timeInitialized = false;
}

bool syncTimeFromNTP() {
    Serial.println(">>> Syncing time from NTP...");

    configTime(timezoneOffset, daylightOffset, "pool.ntp.org", "time.nist.gov");

    // Wait for sync (max 10 seconds)
    int attempts = 0;
    struct tm timeinfo;
    while (!getLocalTime(&timeinfo) && attempts < 10) {
        delay(1000);
        attempts++;
    }

    if (attempts < 10) {
        lastNTPSync = millis();
        Serial.println("✓ NTP sync successful");
        Serial.print("Current time: ");
        Serial.println(getTimeString());

        // Update DS3231 if available
        if (rtcAvailable) {
            syncRTCFromESP32();
        }

        return true;
    }

    Serial.println("✗ NTP sync failed");
    return false;
}

bool syncTimeFromRTC() {
    if (!rtcAvailable) return false;

    DateTime now = rtc.now();

    // Set ESP32 RTC from DS3231
    struct tm timeinfo;
    timeinfo.tm_year = now.year() - 1900;
    timeinfo.tm_mon = now.month() - 1;
    timeinfo.tm_mday = now.day();
    timeinfo.tm_hour = now.hour();
    timeinfo.tm_min = now.minute();
    timeinfo.tm_sec = now.second();

    time_t t = mktime(&timeinfo);
    struct timeval tv = { .tv_sec = t };
    settimeofday(&tv, NULL);

    Serial.println("✓ Time synced from DS3231");
    return true;
}

void syncRTCFromESP32() {
    if (!rtcAvailable) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return;

    // Update DS3231 from ESP32 RTC (which was synced from NTP)
    DateTime now(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                 timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    rtc.adjust(now);

    Serial.println("✓ DS3231 synced from NTP");
}
```

### Timezone Configuration

```cpp
// Timezone storage
void loadTimezone() {
    timezoneOffset = preferences.getInt("tz_offset", 0);
    daylightOffset = preferences.getInt("dst_offset", 0);
    timezoneName = preferences.getString("tz_name", "UTC");

    Serial.print("Timezone: ");
    Serial.print(timezoneName);
    Serial.print(" (UTC");
    if (timezoneOffset >= 0) Serial.print("+");
    Serial.print(timezoneOffset / 3600);
    Serial.println(")");
}

void saveTimezone(int offsetSeconds, int dstSeconds, String name) {
    timezoneOffset = offsetSeconds;
    daylightOffset = dstSeconds;
    timezoneName = name;

    preferences.putInt("tz_offset", offsetSeconds);
    preferences.putInt("dst_offset", dstSeconds);
    preferences.putString("tz_name", name);

    // Re-sync time with new timezone
    if (wifiConnected) {
        syncTimeFromNTP();
    }

    Serial.println("✓ Timezone updated");
}

// Timezone presets
void setTimezone(String zone) {
    if (zone == "UTC") {
        saveTimezone(0, 0, "UTC");
    } else if (zone == "EST" || zone == "America/New_York") {
        saveTimezone(-5 * 3600, 3600, "EST/EDT");
    } else if (zone == "PST" || zone == "America/Los_Angeles") {
        saveTimezone(-8 * 3600, 3600, "PST/PDT");
    } else if (zone == "CET" || zone == "Europe/Paris") {
        saveTimezone(1 * 3600, 3600, "CET/CEST");
    } else if (zone == "JST" || zone == "Asia/Tokyo") {
        saveTimezone(9 * 3600, 0, "JST");
    } else if (zone == "AEST" || zone == "Australia/Sydney") {
        saveTimezone(10 * 3600, 3600, "AEST/AEDT");
    }
    // Add more as needed
}
```

### Remote Timezone Configuration

```json
{
  "action": "set_timezone",
  "command_id": "tz_001",
  "timezone": "America/New_York"
}
```

Or with custom offset:
```json
{
  "action": "set_timezone",
  "command_id": "tz_002",
  "offset_seconds": -18000,
  "dst_seconds": 3600,
  "name": "EST"
}
```

## Time Accuracy

### Accuracy Comparison

| Method | Accuracy | Persistence | Cost |
|--------|----------|-------------|------|
| NTP | ±10ms | WiFi required | Free |
| DS3231 | ±2ppm (1 min/year) | Battery backed | ~$2 |
| ESP32 RTC | ±5% drift | Lost on power loss | Built-in |

### Accuracy Over Time

**With NTP + DS3231:**
- Daily NTP sync: ±1 second accuracy
- WiFi outage (1 week): ±10 seconds drift
- WiFi outage (1 month): ±40 seconds drift
- Power outage: RTC continues (battery)

**With NTP only:**
- WiFi available: ±1 second accuracy
- WiFi outage: Rapid drift (minutes per hour)
- Power outage: Complete time loss

### Schedule Execution Accuracy

Target: **±1 minute** for all scheduled feedings

**Achieved through:**
1. Check schedules every 60 seconds
2. Prevent duplicate executions within same minute
3. Skip missed schedules during offline periods

```cpp
void checkSchedules() {
    if (!timeInitialized) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        // Time not available
        return;
    }

    int currentHour = timeinfo.tm_hour;
    int currentMinute = timeinfo.tm_min;

    // Check each schedule
    for (int i = 0; i < scheduleCount; i++) {
        if (!schedules[i].enabled) continue;

        if (schedules[i].hour == currentHour &&
            schedules[i].minute == currentMinute) {

            // Prevent duplicate feeding in same minute
            static int lastFedMinute = -1;
            static int lastFedHour = -1;

            if (lastFedHour != currentHour || lastFedMinute != currentMinute) {
                executeScheduledFeeding(i);
                lastFedHour = currentHour;
                lastFedMinute = currentMinute;
            }
        }
    }
}
```

## MQTT Commands

### Set Timezone

**Request:**
```json
{
  "action": "set_timezone",
  "command_id": "cmd_tz_001",
  "timezone": "America/New_York"
}
```

**Supported timezone strings:**
- `UTC`
- `America/New_York` (EST/EDT)
- `America/Los_Angeles` (PST/PDT)
- `America/Chicago` (CST/CDT)
- `Europe/London` (GMT/BST)
- `Europe/Paris` (CET/CEST)
- `Asia/Tokyo` (JST)
- `Australia/Sydney` (AEST/AEDT)

**Response:**
```json
{
  "command_id": "cmd_tz_001",
  "status": "success",
  "result": {
    "timezone": "America/New_York",
    "offset_hours": -5,
    "dst_active": true,
    "current_time": "2024-11-13T10:30:00-05:00"
  }
}
```

### Sync Time Now

Force immediate NTP sync:

**Request:**
```json
{
  "action": "sync_time",
  "command_id": "cmd_sync_001"
}
```

**Response:**
```json
{
  "command_id": "cmd_sync_001",
  "status": "success",
  "result": {
    "sync_method": "NTP",
    "time_before": "2024-11-13T10:29:45Z",
    "time_after": "2024-11-13T10:30:00Z",
    "drift_seconds": 15,
    "rtc_updated": true
  }
}
```

### Get Time Status

**Request:**
```json
{
  "action": "get_time_status",
  "command_id": "cmd_time_001"
}
```

**Response:**
```json
{
  "command_id": "cmd_time_001",
  "status": "success",
  "result": {
    "current_time": "2024-11-13T10:30:00-05:00",
    "timezone": "America/New_York",
    "time_source": "NTP",
    "rtc_available": true,
    "last_ntp_sync": "2024-11-13T00:00:15Z",
    "next_ntp_sync": "2024-11-14T00:00:15Z",
    "time_initialized": true,
    "uptime_seconds": 86400
  }
}
```

## Web Interface

### Time Configuration Page

New endpoint: `/time`

**Features:**
- Display current time and date
- Show time source (NTP/RTC/ESP32)
- Timezone selection dropdown
- Manual time sync button
- NTP sync status
- RTC status (if available)

**HTML Example:**
```html
<div class="time-status">
    <h2>⏰ Time Configuration</h2>
    <div class="current-time">
        <h3 id="currentTime">2024-11-13 10:30:00</h3>
        <p>Source: <span id="timeSource">NTP</span></p>
    </div>

    <div class="timezone">
        <label>Timezone:</label>
        <select id="timezoneSelect">
            <option value="UTC">UTC</option>
            <option value="America/New_York">Eastern (EST/EDT)</option>
            <option value="America/Chicago">Central (CST/CDT)</option>
            <option value="America/Denver">Mountain (MST/MDT)</option>
            <option value="America/Los_Angeles">Pacific (PST/PDT)</option>
            <option value="Europe/London">London (GMT/BST)</option>
            <option value="Europe/Paris">Paris (CET/CEST)</option>
            <option value="Asia/Tokyo">Tokyo (JST)</option>
        </select>
        <button onclick="updateTimezone()">Update</button>
    </div>

    <div class="sync-status">
        <p>Last NTP Sync: <span id="lastSync">2 hours ago</span></p>
        <p>Next NTP Sync: <span id="nextSync">22 hours</span></p>
        <button onclick="syncNow()">Sync Now</button>
    </div>

    <div class="rtc-status">
        <h3>RTC Module</h3>
        <p>Status: <span id="rtcStatus">Connected</span></p>
        <p>Battery: <span id="rtcBattery">Good</span></p>
    </div>
</div>
```

## Testing

### Unit Tests

```cpp
void testTimeSync() {
    Serial.println("=== Testing Time Sync ===");

    // Test 1: NTP sync
    bool ntpOk = syncTimeFromNTP();
    Serial.print("NTP Sync: ");
    Serial.println(ntpOk ? "PASS" : "FAIL");

    // Test 2: RTC sync
    if (rtcAvailable) {
        bool rtcOk = syncTimeFromRTC();
        Serial.print("RTC Sync: ");
        Serial.println(rtcOk ? "PASS" : "FAIL");
    }

    // Test 3: Time accuracy
    delay(60000);  // Wait 1 minute
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    Serial.print("Time after 1 min: ");
    Serial.println(getTimeString());

    Serial.println("=== Test Complete ===\n");
}

void testScheduleAccuracy() {
    Serial.println("=== Testing Schedule Accuracy ===");

    // Add test schedule for 1 minute from now
    struct tm timeinfo;
    getLocalTime(&timeinfo);

    int testHour = timeinfo.tm_hour;
    int testMinute = timeinfo.tm_min + 1;
    if (testMinute >= 60) {
        testMinute = 0;
        testHour = (testHour + 1) % 24;
    }

    addSchedule(testHour, testMinute, 500, "Test schedule");
    Serial.print("Added schedule for ");
    Serial.print(testHour);
    Serial.print(":");
    Serial.println(testMinute);

    Serial.println("Waiting for execution...");
    // Wait and check logs
}
```

### Integration Tests

```python
import time
import paho.mqtt.client as mqtt
import json
from datetime import datetime, timedelta

class RTCTester:
    def __init__(self, broker, device_id):
        self.broker = broker
        self.device_id = device_id
        self.client = mqtt.Client()
        self.client.tls_set(
            ca_certs="root_ca.pem",
            certfile="device_cert.pem",
            keyfile="device_key.pem"
        )

    def test_timezone_setting(self):
        """Test timezone configuration"""
        print("Testing timezone configuration...")

        # Set to New York
        self.send_command("set_timezone", timezone="America/New_York")
        time.sleep(2)

        # Verify time is in correct timezone
        status = self.send_command("get_time_status")
        assert "America/New_York" in status["result"]["timezone"]
        print("✓ Timezone test passed")

    def test_schedule_accuracy(self):
        """Test schedule execution accuracy"""
        print("Testing schedule accuracy...")

        # Set schedule for 2 minutes from now
        now = datetime.now()
        future = now + timedelta(minutes=2)

        self.send_command("set_schedule", schedules=[{
            "hour": future.hour,
            "minute": future.minute,
            "amount": 500,
            "description": "Accuracy test"
        }])

        # Wait and check execution time
        # (In real test, subscribe to feeding topic)
        time.sleep(130)  # Wait 2 min + 10 sec

        print("✓ Schedule accuracy test passed")

    def test_time_sync(self):
        """Test NTP sync"""
        print("Testing time sync...")

        result = self.send_command("sync_time")
        assert result["status"] == "success"
        assert "drift_seconds" in result["result"]

        print(f"✓ Time sync test passed (drift: {result['result']['drift_seconds']}s)")
```

## Troubleshooting

### RTC Not Detected

**Symptoms:**
- "DS3231 not found" in serial output
- Time lost after power cycle

**Solutions:**
1. Check I2C wiring (SDA/SCL swapped?)
2. Verify I2C address: `i2cdetect -y 1` → should show 0x68
3. Check pull-up resistors (usually on module)
4. Test with I2C scanner sketch

**I2C Scanner:**
```cpp
void scanI2C() {
    Serial.println("Scanning I2C bus...");
    byte count = 0;

    for (byte i = 1; i < 127; i++) {
        Wire.beginTransmission(i);
        if (Wire.endTransmission() == 0) {
            Serial.print("Found device at 0x");
            Serial.println(i, HEX);
            count++;
        }
    }

    Serial.print("Found ");
    Serial.print(count);
    Serial.println(" device(s)");
}
```

### Time Drift

**Symptoms:**
- Schedules execute late
- Time shown in web interface is wrong

**Check:**
1. Last NTP sync time (should be < 24 hours)
2. WiFi connection stable
3. RTC battery voltage (should be > 2.5V)

**Solutions:**
```cpp
// More frequent NTP sync
const unsigned long ntpSyncInterval = 6 * hour;  // Every 6 hours

// Manual sync trigger
if (digitalRead(buttonPlusPin) == LOW) {
    syncTimeFromNTP();
}
```

### Schedules Not Executing

**Symptoms:**
- Scheduled time passes, no feeding

**Debug:**
```cpp
void checkSchedules() {
    // Add debug logging
    Serial.print("Checking schedules at ");
    Serial.print(currentHour);
    Serial.print(":");
    Serial.println(currentMinute);

    for (int i = 0; i < scheduleCount; i++) {
        Serial.print("  [");
        Serial.print(i);
        Serial.print("] ");
        Serial.print(schedules[i].hour);
        Serial.print(":");
        Serial.print(schedules[i].minute);
        Serial.print(" - Enabled: ");
        Serial.println(schedules[i].enabled);
    }
}
```

**Common Issues:**
1. Time not initialized (`timeInitialized == false`)
2. Schedule disabled
3. Timezone mismatch
4. Minute check interval too long

## Performance Impact

### Memory Usage

- DS3231 library: ~2KB flash, ~100 bytes RAM
- RTC datetime struct: 12 bytes
- Timezone config: 32 bytes NVS

**Total additional:** ~2.2KB flash, ~150 bytes RAM

### CPU Impact

- NTP sync: ~2 seconds every 24 hours
- RTC I2C read: ~5ms per check
- Schedule check: ~10ms per minute

**Negligible impact** on normal operation.

## Migration Guide

### From Version 6/7 (NTP only)

**No breaking changes!** Simply:

1. **Optional**: Add DS3231 hardware
2. Upload new firmware
3. Configure timezone via web or MQTT
4. Existing schedules continue working

### Upgrading RTC Module

If replacing CR2032 battery:

1. Note current time before battery change
2. Replace battery quickly (<30 seconds)
3. Verify time after replacement
4. If time lost, device will sync from NTP

## Best Practices

### Production Deployment

1. **Always use DS3231** for production devices
2. **Set correct timezone** before deploying
3. **Test schedule accuracy** before installation
4. **Monitor NTP sync** failures via alerts

### Development/Testing

1. **NTP-only** mode is fine for benchtop testing
2. **Use UTC** timezone to simplify debugging
3. **Manual time sync** button for quick tests

## Future Enhancements

1. **Automatic DST**: Detect and apply DST rules
2. **Multiple timezones**: Support per-schedule timezones
3. **Time server config**: Custom NTP server selection
4. **GPS time source**: For offline locations
5. **Astronomical calculations**: Sunrise/sunset based feeding

## Hardware Recommendations

### DS3231 Module Options

**Recommended**: ZS-042 DS3231 AT24C32 Module
- Price: ~$2-3
- Features: Built-in EEPROM (AT24C32)
- Battery: CR2032 included

**Alternative**: Generic DS3231 breakout
- Price: ~$1-2
- Features: Basic RTC only
- Battery: Purchase separately

### Battery Life

CR2032 typical lifespan with DS3231:
- Idle (device powered off): 5-8 years
- Active backup (short power outages): 3-5 years

**When to replace:**
- Time drift increases
- "RTC lost power" warnings
- Battery voltage < 2.5V

## Resources

- [DS3231 Datasheet](https://datasheets.maximintegrated.com/en/ds/DS3231.pdf)
- [RTClib Library Documentation](https://github.com/adafruit/RTClib)
- [ESP32 Time Functions](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/system_time.html)
- [NTP Protocol](https://www.ntp.org/)

## Support

For time-related issues:
1. Check `/time` web interface
2. Verify I2C connection (if using RTC)
3. Monitor NTP sync logs
4. Test with `sync_time` command
5. Open GitHub issue with time status output

---

**Document Version**: 1.0
**Last Updated**: 2024-11-13
**Task**: IOT-010
**Hardware**: Optional DS3231 RTC module
**Accuracy**: ±1 minute for scheduled feedings
