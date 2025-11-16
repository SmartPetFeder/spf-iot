# PetFeeder IoT - Quick Start Guide

## 📦 Choose Your Version

We provide **10 versions** of the PetFeeder firmware. Pick the one that fits your needs:

| Version | Best For | Complexity | Setup Time |
|---------|----------|------------|------------|
| **01. Servo Motor** | Initial servo testing | ⭐ Very Easy | 2 min |
| **02. Basic ESP32** | Hardware testing | ⭐ Easy | 5 min |
| **03. WiFi** | Home network with config.h | ⭐⭐ Medium | 10 min |
| **04. BLE Provisioning** | Multiple devices, no hardcoding | ⭐⭐⭐ Advanced | 15 min |
| **05. MQTT** | Basic MQTT (no TLS) | ⭐⭐⭐ Advanced | 20 min |
| **06. Secure MQTT** | HiveMQ Cloud with TLS | ⭐⭐⭐⭐ Expert | 25 min |
| **07. Remote Commands** | MQTT + remote control | ⭐⭐⭐⭐ Expert | 25 min |
| **08. RTC Timekeeping** | Accurate scheduling with RTC | ⭐⭐⭐⭐ Expert | 30 min |
| **09. Multi-Day Schedule** | Day-specific schedules | ⭐⭐⭐⭐ Expert | 30 min |
| **10. Feeding History** | Complete with history tracking | ⭐⭐⭐⭐⭐ Expert | 35 min |

---

## Version 1: Servo Motor Only

**File:** `1_petfeeder_servo_motor.ino`

### Features
✅ Basic servo control
✅ Button controls
✅ Learning tool
❌ No ESP32 features
❌ No auto-feeding
❌ No WiFi

### When to Use
- First time with Arduino
- Testing servo motor only
- Learning servo control basics

### Setup
1. Upload `1_petfeeder_servo_motor.ino` to any Arduino
2. Test servo movement

📖 **Full Guide:** `1_SERVO_MOTOR.md`

---

## Version 2: Nano ESP32 Basic

**File:** `2_petfeeder_nano_esp32.ino`

### Features
✅ Servo motor control
✅ Button controls (dispense, +/-)
✅ Auto-feeding (12 hour timer)
✅ Serial debugging
✅ ESP32 optimized
❌ No WiFi
❌ No remote control

### When to Use
- Testing ESP32 hardware
- No internet needed
- Offline operation
- Simple operation

### Setup
1. Upload `2_petfeeder_nano_esp32.ino`
2. Done! Use buttons to control

📖 **Full Guide:** `2_NANO_ESP32_SETUP.md`

---

## Version 3: WiFi (config.h Configuration)

**File:** `03_petfeeder_wifi.ino`
**Config:** `config.h` (copy from `config.h.template`)

### Features
✅ All basic features
✅ WiFi connectivity
✅ Web interface
✅ Remote control
✅ REST API
✅ Time synchronization (NTP)
✅ Statistics tracking
✅ Configuration file (no hardcoding in .ino)

### When to Use
- Single device at home
- Have access to Arduino IDE
- Prefer configuration files over code editing
- Quick WiFi setup

### Setup
1. Copy `config.h.template` to `config.h`
2. Edit `config.h` with your credentials:
   ```cpp
   #define WIFI_SSID     "YourNetwork"
   #define WIFI_PASSWORD "YourPassword"
   ```
3. Upload `03_petfeeder_wifi.ino`
4. Open Serial Monitor for IP address
5. Access web interface

📖 **Full Guide:** `03_WIFI_SETUP.md`

---

## Version 4: BLE Provisioning (No Hardcoding!)

**File:** `04_petfeeder_ble_provisioning.ino`
**Config:** `config.h` (provides defaults, can be overridden via BLE)

### Features
✅ All WiFi features
✅ BLE configuration via smartphone
✅ Persistent credential storage
✅ Factory reset support
✅ No code editing needed
✅ Production ready
✅ User-friendly setup

### When to Use
- Multiple devices
- Non-technical users
- Want easy reconfiguration
- Professional deployment
- Don't want credentials in code

### Setup
1. Upload `04_petfeeder_ble_provisioning.ino`
2. Install "nRF Connect" app on phone
3. Connect via Bluetooth
4. Send WiFi credentials
5. Done!

📖 **Full Guide:** `04_BLE_PROVISIONING.md`

---

## Version 5-10: MQTT & Advanced Features ⭐ RECOMMENDED!

### Version 05: Basic MQTT (No TLS)

**File:** `05_petfeeder_mqtt.ino`
**Config:** `config.h` (WiFi + MQTT broker settings)

**Features:**
✅ All BLE features
✅ Basic MQTT connectivity (no TLS)
✅ Real-time status publishing
✅ Remote commands via MQTT
✅ Offline message buffering

**Note:** For HiveMQ Cloud, use version 06+ which supports TLS.

---

### Version 06: Secure MQTT with TLS ⭐ HiveMQ Ready!

**File:** `06_petfeeder_secure.ino`
**Config:** `config.h` (includes HiveMQ Cloud settings!)

**Features:**
✅ All version 05 features
✅ **TLS/SSL encryption**
✅ **HiveMQ Cloud support**
✅ X.509 certificate authentication
✅ Secure credential storage
✅ Certificate rotation
✅ Authentication logging

**Perfect For:**
- **HiveMQ Cloud** (pre-configured in config.h!)
- Production deployments
- Secure cloud connectivity
- AWS IoT Core, Azure IoT Hub

**Setup:**
1. Copy `config.h.template` to `config.h`
2. Edit with your HiveMQ Cloud credentials:
   ```cpp
   #define MQTT_BROKER   "your-cluster.s1.eu.hivemq.cloud"
   #define MQTT_USER     "your-username"
   #define MQTT_PASSWORD "your-password"
   ```
3. Upload `06_petfeeder_secure.ino`
4. Connect automatically!

---

### Version 07-10: Advanced Features

**07: Remote Commands** - Schedule management, OTA updates, command acknowledgment
**08: RTC Timekeeping** - DS3231 RTC support, accurate scheduling
**09: Multi-Day Scheduling** - Day-of-week specific schedules (Mon-Sun)
**10: Feeding History** - Complete with 100-event circular buffer, history tracking

📖 **Full Guides:** `05_MQTT_SETUP.md`, `06_DEVICE_AUTH_SECURITY.md`, `07_REMOTE_COMMANDS.md`, `08_RTC_TIMEKEEPING.md`, `09_MULTI_SCHEDULE.md`, `10_FEEDING_HISTORY.md`

---

## Feature Comparison

| Feature | V1 Servo | V2 Basic | V3 WiFi | V4 BLE | V5 MQTT |
|---------|----------|----------|---------|--------|---------|
| **Servo Control** | ✅ | ✅ | ✅ | ✅ | ✅ |
| **Button Controls** | ✅ | ✅ | ✅ | ✅ | ✅ |
| **Auto-Feeding** | ❌ | ✅ | ✅ | ✅ | ✅ |
| **Serial Debug** | ✅ | ✅ | ✅ | ✅ | ✅ |
| **WiFi** | ❌ | ❌ | ✅ | ✅ | ✅ |
| **Web Interface** | ❌ | ❌ | ✅ | ✅ | ✅ |
| **REST API** | ❌ | ❌ | ✅ | ✅ | ✅ |
| **NTP Time** | ❌ | ❌ | ✅ | ✅ | ✅ |
| **BLE Setup** | ❌ | ❌ | ❌ | ✅ | ✅ |
| **No Hardcoding** | N/A | N/A | ❌ | ✅ | ✅ |
| **Factory Reset** | ❌ | ❌ | ❌ | ✅ | ✅ |
| **MQTT** | ❌ | ❌ | ❌ | ❌ | ✅ |
| **Cloud Integration** | ❌ | ❌ | ❌ | ❌ | ✅ |
| **Remote Commands** | ❌ | ❌ | ⚠️ Local | ⚠️ Local | ✅ Cloud |
| **Offline Buffer** | ❌ | ❌ | ❌ | ❌ | ✅ |
| **Multi-Device** | ✅ | ✅ | ⚠️ | ✅ | ✅ |

---

## Recommended Progression

### Week 1: Hardware Testing
```
Start: Version 01-02 (Servo Motor → Basic ESP32)
Goal: Verify hardware works
Time: 2 hours
```

### Week 2: Local Network
```
Upgrade: Version 03-04 (WiFi → BLE Provisioning)
Goal: Remote control via web interface
Time: 3 hours
```

### Week 3: HiveMQ Cloud Integration ⭐ Recommended!
```
Upgrade: Version 06 (Secure MQTT with HiveMQ)
Goal: Cloud connectivity with TLS
Time: 4 hours
```

### Week 4: Advanced Features
```
Upgrade: Version 10 (Complete System)
Goal: Full featured PetFeeder with history
Time: 5 hours
```

---

## Quick Setup Flow

### Option A: Fast Testing (V2)
```
1. Connect servo to D9
2. Connect buttons (D5, D6, D7)
3. Upload 2_petfeeder_nano_esp32.ino
4. Press D5 to feed
✅ Done in 5 minutes!
```

### Option B: HiveMQ Cloud Deployment (V06) ⭐ Recommended!
```
1. Sign up for HiveMQ Cloud (free tier)
2. Copy config.h.template to config.h
3. Edit config.h with HiveMQ credentials
4. Upload 06_petfeeder_secure.ino
5. Device connects automatically!
✅ Done in 15 minutes with config.h!
```

### Option C: Full Production (V10)
```
1. Complete Option B setup
2. Upload 10_petfeeder_history.ino
3. Get full features: schedules, history, RTC
✅ Production-ready PetFeeder!
```

---

## Common Operations

### Feed Pet Now

| Method | V1 | V2 | V3 | V4 | V5 |
|--------|----|----|----|----|-----|
| Button | ✅ D5 | ✅ D5 | ✅ D5 | ✅ D5 | ✅ D5 |
| Web | ❌ | ❌ | ✅ | ✅ | ✅ |
| API | ❌ | ❌ | ✅ HTTP | ✅ HTTP | ✅ HTTP + MQTT |
| MQTT | ❌ | ❌ | ❌ | ❌ | ✅ |

### Change Serving Size

| Method | V1 | V2 | V3 | V4 | V5 |
|--------|----|----|----|----|-----|
| Button | ✅ D7/D6 | ✅ D7/D6 | ✅ D7/D6 | ✅ D7/D6 | ✅ D7/D6 |
| Web | ❌ | ❌ | ✅ | ✅ | ✅ |
| MQTT | ❌ | ❌ | ❌ | ❌ | ✅ |

### Factory Reset

| Method | V1 | V2 | V3 | V4 | V5 |
|--------|----|----|----|----|-----|
| Reset | Re-upload | Re-upload | Re-upload | Hold D7 5s | Hold D7 5s |

---

## Hardware Requirements

All versions use the same hardware:

### Required
- Arduino Nano ESP32
- Servo motor (5V)
- 3x Push buttons
- Power supply (5V 2A)
- Jumper wires

### Optional (V5 MQTT)
- MQTT Broker (local or cloud)
- Internet connection

### Pin Connections
```
D9  → Servo Signal
D5  → Dispense Button
D6  → Minus Button
D7  → Plus Button
GND → All grounds
5V  → Servo power (external recommended)
```

---

## Software Requirements

### All Versions
- Arduino IDE
- ESP32 board support (V2-V5)
- ESP32Servo library (V2-V5)

### Version 3-4-5 Additional
- WiFi libraries (built-in)
- WebServer library (built-in)
- Preferences library (built-in)

### Version 4-5 Additional
- BLE libraries (built-in)

### Version 5 Additional
- **PubSubClient** library (MQTT)
- **ArduinoJson** library

Install via: `Sketch > Include Library > Manage Libraries`

---

## Troubleshooting Quick Reference

### Servo Not Moving
1. Check power supply (needs 2A)
2. Verify D9 connection
3. Check Serial Monitor

### WiFi Issues (V3-4-5)
1. Verify 2.4GHz network
2. Check SSID/password
3. Check signal strength

### BLE Not Found (V4-5)
1. Enable Bluetooth on phone
2. Check LED is blinking
3. Look for "PetFeeder-XXXXXX"

### MQTT Not Connecting (V5)
1. Verify broker running
2. Check broker IP/port
3. Test with MQTT Explorer
4. Check credentials

---

## Next Steps After Setup

### With Version 2-3
- Test all buttons
- Monitor feeding times
- Access web interface

### With Version 4
- Configure multiple devices
- Test factory reset
- Share with family

### With Version 5
- Build mobile app
- Setup cloud dashboards
- Enable data analytics
- Configure alerts
- Manage multiple feeders

---

## Support & Documentation

### Documentation Index

| Document | Description |
|----------|-------------|
| `1_SERVO_MOTOR.md` | Basic servo setup |
| `2_NANO_ESP32_SETUP.md` | ESP32 hardware setup |
| `3_WIFI_SETUP.md` | WiFi version guide |
| `4_BLE_PROVISIONING.md` | BLE configuration |
| `5_MQTT_SETUP.md` | MQTT cloud integration ⭐ |
| `QUICK_START.md` | This file |

### Getting Help

1. **Check Serial Monitor** - Primary debugging tool
2. **Read version-specific guide** - Detailed troubleshooting
3. **Test hardware individually** - Isolate problems
4. **Check LED patterns** - Device status indicators

---

## FAQ

**Q: Which version should I start with?**
A: Start with V02 (Basic) to test hardware, then upgrade to V06 (HiveMQ) or V10 (Complete) for full features.

**Q: What's the easiest way to set up HiveMQ Cloud?**
A: Use V06 or later with config.h! Just copy config.h.template, add your HiveMQ credentials, and upload. No BLE configuration needed!

**Q: Can I switch between versions?**
A: Yes! Just upload different firmware. (V04-10 will keep stored credentials)

**Q: Do I need MQTT broker for V05-10?**
A: Yes, but V06-10 are pre-configured for HiveMQ Cloud (free tier available)!

**Q: Can I use config.h for all settings?**
A: Yes! V03-10 all use config.h for WiFi. V06-10 also use config.h for MQTT settings with HiveMQ defaults.

**Q: What's the difference between V05 and V06?**
A: V05 = Basic MQTT (no TLS). V06+ = Secure MQTT with TLS, perfect for HiveMQ Cloud!

**Q: Which version supports HiveMQ Cloud?**
A: V06-10 all support HiveMQ Cloud with TLS and are pre-configured in config.h!

**Q: Can I control multiple feeders?**
A: Yes with V06-10! Each device has unique ID. Control all via MQTT.

**Q: What's the most complete version?**
A: V10 (Feeding History) has everything: TLS, commands, RTC, schedules, and history tracking.

---

**Last Updated:** 2025-11-16
**Current Version:** 10.0 - Complete System with History
**Hardware:** Arduino Nano ESP32
**Latest Features:** HiveMQ Cloud (config.h), TLS/SSL, Multi-day schedules, Feeding history, RTC timekeeping
**Recommended:** V06 (HiveMQ Cloud) or V10 (Complete)
