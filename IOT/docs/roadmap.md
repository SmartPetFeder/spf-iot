# IoT Development Roadmap - PetFeeder Project

---

## EPIC 1: Hardware Setup & Basic Connectivity

### IOT-001: ESP32 Development Environment Setup

**Priority:** Highest  
**Story Points:** 3  
**Description:** Set up the development environment for ESP32-based IoT device

**Acceptance Criteria:**

- [ ] Install Arduino IDE or PlatformIO
- [ ] Install ESP32 board support
- [ ] Install required libraries (ESP32Servo, WiFi, etc.)
- [ ] Test basic "Hello World" sketch on ESP32
- [ ] Document setup process

**Technical Notes:**

- Current code uses ESP32Servo library
- Serial communication at 57600 baud

---

### IOT-002: Migrate Arduino Code to ESP32

**Priority:** High  
**Story Points:** 5  
**Description:** Port the existing servo motor code to ESP32 platform

**Acceptance Criteria:**

- [ ] Update pin assignments for ESP32 (currently set for Arduino)
- [ ] Test servo motor control on ESP32
- [ ] Verify button inputs work correctly
- [ ] Confirm timing functions work properly
- [ ] Test auto-feeding after 12-hour interval

**Current Issues:**

- Pin 9 may not support PWM on all ESP32 boards - verify GPIO compatibility
- Serial debugging already implemented

---

### IOT-003: WiFi Connectivity Implementation

**Priority:** Highest  
**Story Points:** 5  
**Description:** Add WiFi connectivity to ESP32 for cloud communication

**Acceptance Criteria:**

- [ ] Implement WiFi connection using stored credentials
- [ ] Add WiFi configuration mode (AP mode for initial setup)
- [ ] Implement connection retry logic with exponential backoff
- [ ] Add WiFi status LED indicator
- [ ] Handle disconnection/reconnection gracefully
- [ ] Log connection status to Serial

**Technical Specs:**

- Support 802.11 b/g/n (2.4GHz)
- Store WiFi credentials in EEPROM/NVS

---

### IOT-004: Bluetooth Setup for Initial Configuration

**Priority:** Medium  
**Story Points:** 5  
**Description:** Implement Bluetooth for device pairing and initial WiFi setup

**Acceptance Criteria:**

- [ ] Enable BLE on ESP32
- [ ] Create BLE service for WiFi configuration
- [ ] Accept WiFi credentials via BLE
- [ ] Store credentials securely
- [ ] Implement timeout for BLE mode
- [ ] Test with mobile app prototype

---

## EPIC 2: Sensor Integration

#### **IOT-005: Load Cell Integration for Food Weight Measurement**

**Priority:** High  
**Story Points:** 8  
**Description:** Add load cells to measure food dispensed and remaining

**Acceptance Criteria:**

- [ ] Wire HX711 load cell amplifier to ESP32
- [ ] Install HX711 library
- [ ] Calibrate load cell for accurate weight measurement
- [ ] Implement tare function
- [ ] Measure food weight before and after dispensing
- [ ] Calculate remaining food level
- [ ] Test accuracy (±5g tolerance)

**Hardware Required:**

- HX711 load cell amplifier
- 5kg load cell (or appropriate capacity)

---

### IOT-006: Food Level Sensor Implementation

**Priority:** Medium  
**Story Points:** 5  
**Description:** Add ultrasonic or IR sensor to measure food reservoir level

**Acceptance Criteria:**

- [ ] Choose sensor type (ultrasonic HC-SR04 or IR distance sensor)
- [ ] Wire sensor to ESP32
- [ ] Implement distance-to-level conversion
- [ ] Set threshold for "low food" alert
- [ ] Filter sensor noise
- [ ] Log level changes

**Alternative:** Use load cell data from IOT-005 instead

---

## EPIC 3: Communication & Cloud Integration

### IOT-007: MQTT Client Implementation

**Priority:** Highest  
**Story Points:** 8  
**Description:** Implement MQTT protocol for device-to-cloud communication

**Acceptance Criteria:**

- [ ] Install PubSubClient library for MQTT
- [ ] Connect to MQTT broker (AWS IoT, Azure IoT Hub, or self-hosted)
- [ ] Implement TLS/SSL for secure connection
- [ ] Publish device status every 30 seconds
- [ ] Publish feeding events immediately
- [ ] Subscribe to command topics
- [ ] Implement message queue for offline buffering
- [ ] Handle reconnection automatically

**Topics Structure:**

```
petfeeder/{device_id}/status
petfeeder/{device_id}/feeding
petfeeder/{device_id}/commands
petfeeder/{device_id}/alerts
```

---

### IOT-008: Device Authentication & Security

**Priority:** Highest  
**Story Points:** 8  
**Description:** Implement secure device authentication

**Acceptance Criteria:**

- [x] Generate unique device ID
- [x] Implement X.509 certificate-based authentication
- [x] Store certificates securely in flash
- [x] Implement mutual TLS authentication
- [x] Add certificate rotation mechanism
- [x] Log authentication attempts

**Implementation:**
- Firmware version 6.0.0-secure (`6_petfeeder_secure.ino`)
- Certificate management via `certs.h`
- Comprehensive authentication logging
- Web interface at `/security` for monitoring
- MQTT topic `petfeeder/{device_id}/auth` for remote logging
- Full documentation in `docs/6_DEVICE_AUTH_SECURITY.md`

---

### IOT-009: Remote Commands Handler

**Priority:** High  
**Story Points:** 5  
**Description:** Implement handlers for remote commands from mobile app

**Acceptance Criteria:**

- [x] Parse JSON commands from MQTT
- [x] Implement manual dispense command
- [x] Implement schedule update command
- [x] Implement serving size adjustment command
- [x] Implement firmware update trigger
- [x] Send command acknowledgment
- [x] Handle malformed commands gracefully

**Command Examples:**

```json
{"action": "dispense", "amount": 1400}
{"action": "set_schedule", "schedules": [{"hour": 8, "minute": 0, "amount": 1400}]}
{"action": "adjust_serving", "delta": 150}
{"action": "firmware_update", "url": "https://example.com/firmware.bin"}
```

**Implementation:**
- Enhanced MQTT callback with command routing and validation
- Schedule management with NVS storage (max 10 schedules per device)
- OTA firmware update support (ArduinoOTA + HTTP update methods)
- Command acknowledgment system via new MQTT topics
- MQTT topics: `petfeeder/{device_id}/command/ack` and `command/result`
- Comprehensive error handling for malformed JSON and invalid parameters
- Full API documentation in `docs/7_REMOTE_COMMANDS.md` with examples
- Implementation extends version 6.0.0-secure firmware

---

## EPIC 4: Scheduling & Automation

### IOT-010: RTC Integration for Accurate Timekeeping

**Priority:** High  
**Story Points:** 5  
**Description:** Add Real-Time Clock for accurate scheduling

**Acceptance Criteria:**

- [x] Wire DS3231 RTC module to ESP32
- [x] Install RTClib library
- [x] Sync RTC with NTP server on boot
- [x] Implement periodic NTP sync (daily)
- [x] Handle timezone configuration
- [x] Persist schedule across reboots

**Implementation:**
- Hybrid time system: NTP (primary) + DS3231 (optional) + ESP32 RTC (fallback)
- I2C communication with DS3231 (SDA: GPIO10, SCL: GPIO9)
- Automatic NTP sync every 24 hours with RTC backup
- Configurable timezone support (offset + DST)
- MQTT commands: `set_timezone`, `sync_time`, `get_time_status`
- Web interface: `/time` for time configuration
- Accuracy: ±1 minute for scheduled feedings
- DS3231 battery backup (CR2032) for offline operation
- Complete wiring diagrams and troubleshooting guide
- Full documentation in `docs/8_RTC_TIMEKEEPING.md`
- NTP-only mode available (RTC module optional)

**Alternative:** Use NTP-only solution without external RTC

---

### IOT-011: Multi-Schedule Programming

**Priority:** Medium  
**Story Points:** 8  
**Description:** Implement multiple daily feeding schedules

**Acceptance Criteria:**

- [x] Support up to 10 scheduled feedings per day (implemented in IOT-009)
- [x] Store schedules in non-volatile memory (EEPROM/NVS) (implemented in IOT-009)
- [x] Allow different schedules for different days (implemented in IOT-011)
- [x] Check schedule every minute (implemented in IOT-009)
- [x] Execute scheduled feedings accurately (±1 minute) (implemented in IOT-010)
- [x] Skip missed schedules if device was offline (implemented in IOT-009)
- [x] Log all scheduled feedings (implemented in IOT-009)

**Implementation:**
- Day-of-week bitmask system (7 bits for Sun-Sat)
- Predefined patterns: Everyday, Weekdays (Mon-Fri), Weekends (Sat-Sun)
- MQTT command support: `{"days": [0,1,2,3,4,5,6]}` for day selection
- Helper functions: dayArrayToBitmask, bitmaskToDayString, isDayActive
- Web interface displays day-of-week for each schedule
- Efficient storage: only 1 additional byte per schedule in NVS
- Full backward compatibility: existing schedules default to "Everyday"
- Firmware version 9.0.0-multiday (2465 lines)
- Use cases: Weekday vs weekend schedules, vacation mode, special day patterns

---

### IOT-012: Feeding History Tracking

**Priority:** Medium  
**Story Points:** 5  
**Description:** Track and store feeding history locally

**Acceptance Criteria:**

- [x] Store last 100 feeding events in flash (implemented in IOT-012)
- [x] Record timestamp, amount, and type (manual/scheduled/auto) (implemented in IOT-012)
- [x] Sync history to cloud periodically (implemented in IOT-012)
- [x] Implement circular buffer for efficient storage (implemented in IOT-012)
- [x] Export history via API (implemented in IOT-012)

**Implementation:**
- Circular buffer storing last 100 feeding events with automatic rollover
- FeedingEvent structure: timestamp (Unix), amount (ms), type, description
- NVS persistence with ~3KB storage, saves every 10 events
- Automatic tracking for all feeding types (manual, scheduled, auto, remote)
- Hourly cloud sync to MQTT topic `petfeeder/{device_id}/history`
- MQTT commands: `get_history`, `clear_history`
- Web interface at `/history` with color-coded event types
- Full timestamp support using RTC (IOT-010)
- JSON export with human-readable datetime strings
- Firmware version 10.0.0-history (2707 lines)
- Memory efficient: ~5KB RAM, ~3KB NVS, 4KB JSON buffer

---

## EPIC 5: Alert & Monitoring System

### IOT-013: Low Food Level Alerts

**Priority:** High  
**Story Points:** 3  
**Description:** Send alerts when food level is low

**Acceptance Criteria:**

- [ ] Monitor food level continuously
- [ ] Trigger alert at configurable threshold (default: 10%)
- [ ] Send MQTT alert message
- [ ] Repeat alert daily until refilled
- [ ] Detect refill and send confirmation

---

### IOT-014: Malfunction Detection

**Priority:** High  
**Story Points:** 5  
**Description:** Detect and report hardware malfunctions

**Acceptance Criteria:**

- [ ] Detect servo motor jam/blockage
- [ ] Detect sensor failures
- [ ] Detect WiFi connection loss
- [ ] Send critical alerts immediately
- [ ] Implement safe mode on critical failure
- [ ] Log all errors with timestamps

---

### IOT-015: Watchdog Timer Implementation

**Priority:** Medium  
**Story Points:** 3  
**Description:** Add watchdog timer to prevent system hangs

**Acceptance Criteria:**

- [ ] Enable ESP32 hardware watchdog
- [ ] Set appropriate timeout (e.g., 30 seconds)
- [ ] Feed watchdog in main loop
- [ ] Log watchdog resets
- [ ] Implement soft reset recovery

---

## EPIC 6: Power Management

#### **IOT-016: Power Consumption Optimization**

**Priority:** Low  
**Story Points:** 5  
**Description:** Optimize power usage for potential battery backup

**Acceptance Criteria:**

- [ ] Implement WiFi sleep mode between communications
- [ ] Power down servo when not in use (already implemented)
- [ ] Reduce CPU frequency when idle
- [ ] Measure current consumption
- [ ] Document power requirements

---

## EPIC 7: OTA Updates & Maintenance*

### IOT-017: Over-The-Air (OTA) Firmware Updates

**Priority:** High  
**Story Points:** 8  
**Description:** Enable remote firmware updates

**Acceptance Criteria:**

- [ ] Implement Arduino OTA or HTTP OTA
- [ ] Verify firmware signature before update
- [ ] Implement rollback on failed update
- [ ] Show update progress via LED
- [ ] Test update process thoroughly
- [ ] Version firmware and track in device status

---

### IOT-018: Factory Reset & Recovery Mode

**Priority:** Medium  
**Story Points:** 3  
**Description:** Implement factory reset for troubleshooting

**Acceptance Criteria:**

- [ ] Trigger factory reset via button combination
- [ ] Clear all stored credentials and settings
- [ ] Reset to BLE configuration mode
- [ ] Log reset events
- [ ] Document reset procedure

---

## EPIC 8: Testing & Validation

### IOT-019: Unit Tests for Core Functions

**Priority:** Medium  
**Story Points:** 5  
**Description:** Create automated tests for critical functions

**Acceptance Criteria:**

- [ ] Test dispense logic with various serving times
- [ ] Test button input handling
- [ ] Test schedule parsing and execution
- [ ] Test MQTT message handling
- [ ] Document test coverage

---

### IOT-020: Integration Testing with Backend

**Priority:** High  
**Story Points:** 8  
**Description:** End-to-end testing with cloud backend

**Acceptance Criteria:**

- [ ] Test device registration flow
- [ ] Test command execution from app
- [ ] Test data synchronization
- [ ] Test offline/online transitions
- [ ] Test alert delivery
- [ ] Load test with multiple concurrent commands

---

## Quick Start Recommendations

I recommend starting in this order:

1. **Week 1**: IOT-001, IOT-002 → Get basic hardware working
2. **Week 2**: IOT-003, IOT-007 → Add connectivity
3. **Week 3**: IOT-005, IOT-011 → Add sensors and scheduling
4. **Week 4**: IOT-009, IOT-013 → Remote control and alerts
5. **Week 5**: IOT-017, IOT-020 → Updates and testing