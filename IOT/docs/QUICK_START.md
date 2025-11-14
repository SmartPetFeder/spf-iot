# PetFeeder IoT - Quick Start Guide

## 📦 Choose Your Version

We provide **5 versions** of the PetFeeder firmware. Pick the one that fits your needs:

| Version | Best For | Complexity | Setup Time |
|---------|----------|------------|------------|
| **1. Servo Motor** | Initial servo testing | ⭐ Very Easy | 2 min |
| **2. Basic ESP32** | Hardware testing | ⭐ Easy | 5 min |
| **3. WiFi** | Home network, single device | ⭐⭐ Medium | 10 min |
| **4. BLE Provisioning** | Multiple devices, no hardcoding | ⭐⭐⭐ Advanced | 15 min |
| **5. MQTT** | Cloud integration, IoT platforms | ⭐⭐⭐⭐ Expert | 20 min |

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

## Version 3: WiFi (Hardcoded Credentials)

**File:** `3_petfeeder_wifi.ino`
**Config:** `config.h`

### Features
✅ All basic features
✅ WiFi connectivity
✅ Web interface
✅ Remote control
✅ REST API
✅ Time synchronization (NTP)
✅ Statistics tracking
❌ Hardcoded credentials

### When to Use
- Single device at home
- Have access to Arduino IDE
- Okay editing code files
- Quick WiFi setup

### Setup
1. Edit `config.h` with WiFi credentials:
   ```cpp
   #define WIFI_SSID     "YourNetwork"
   #define WIFI_PASSWORD "YourPassword"
   ```
2. Upload `3_petfeeder_wifi.ino`
3. Open Serial Monitor for IP address
4. Access web interface

📖 **Full Guide:** `3_WIFI_SETUP.md`

---

## Version 4: BLE Provisioning (No Hardcoding!)

**File:** `4_petfeeder_ble_provisioning.ino`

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
1. Upload `4_petfeeder_ble_provisioning.ino`
2. Install "nRF Connect" app on phone
3. Connect via Bluetooth
4. Send WiFi credentials
5. Done!

📖 **Full Guide:** `4_BLE_PROVISIONING.md`

---

## Version 5: MQTT Cloud Integration ⭐ NEW!

**File:** `5_petfeeder_mqtt.ino`

### Features
✅ All BLE Provisioning features
✅ MQTT cloud connectivity
✅ Real-time status publishing
✅ Remote commands via MQTT
✅ Offline message buffering
✅ IoT platform integration (AWS, Azure, etc.)
✅ Mobile app backend ready
✅ Multi-device fleet management
✅ Data analytics ready

### When to Use
- Cloud integration needed
- Building mobile app
- Want remote access from anywhere
- Need data analytics
- Managing multiple feeders
- Enterprise deployment

### Setup
1. Setup MQTT broker (Mosquitto, HiveMQ, AWS IoT)
2. Upload `5_petfeeder_mqtt.ino`
3. Configure via BLE:
   - WiFi credentials
   - MQTT broker address
   - MQTT credentials (optional)
4. Test with MQTT Explorer

📖 **Full Guide:** `5_MQTT_SETUP.md`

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
Start: Version 1 (Servo Motor)
Goal: Verify servo works
Time: 1 hour
```

### Week 2: ESP32 Integration
```
Upgrade: Version 2 (Basic ESP32)
Goal: Test all buttons and auto-feeding
Time: 2 hours
```

### Week 3: Local Network
```
Upgrade: Version 3 (WiFi) or Version 4 (BLE)
Goal: Remote control via web interface
Time: 3 hours
```

### Week 4: Cloud Integration
```
Upgrade: Version 5 (MQTT)
Goal: Cloud connectivity and remote access
Time: 4 hours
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

### Option B: Production Deployment (V5)
```
1. Setup MQTT broker (Mosquitto or HiveMQ)
2. Upload 5_petfeeder_mqtt.ino
3. Open nRF Connect app
4. Configure WiFi + MQTT via BLE
5. Test with MQTT Explorer
✅ Done in 20 minutes!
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
A: Start with V2 (Basic) to test hardware, then upgrade to V5 (MQTT) for full features.

**Q: Can I switch between versions?**
A: Yes! Just upload different firmware. (V4-5 will keep stored credentials)

**Q: Do I need MQTT broker for V5?**
A: Yes, but you can use free options like local Mosquitto or HiveMQ Cloud.

**Q: Can I use V5 without MQTT?**
A: Yes! It works like V4 if MQTT is not configured. Web interface still available.

**Q: What's the difference between V4 and V5?**
A: V5 adds MQTT for cloud connectivity. V4 is local network only.

**Q: How do I update from V4 to V5?**
A: Just upload V5 firmware. Your WiFi credentials are preserved. Add MQTT via BLE.

**Q: Is V5 secure?**
A: Basic version uses no TLS. Suitable for private networks. For production, implement TLS/certificates.

**Q: Can I control multiple feeders?**
A: Yes with V5! Each device has unique ID. Control all via MQTT.

**Q: Does V5 work offline?**
A: Yes! Queues messages when offline, sends when reconnected. Local web interface always works.

---

**Last Updated:** 2025-11-13
**Current Version:** 5.0 - MQTT Integration
**Hardware:** Arduino Nano ESP32
**Latest Features:** Cloud integration, MQTT messaging, Offline buffering
