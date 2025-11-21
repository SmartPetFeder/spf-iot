# Integration Testing Guide (IOT-020)

## Overview

This document describes end-to-end integration testing procedures for the PetFeeder system, covering device registration, command execution, data synchronization, offline/online transitions, alert delivery, and load testing.

**Test Environment Requirements:**
- Physical PetFeeder device with firmware 12.0.0-complete
- MQTT broker (HiveMQ Cloud, AWS IoT, or local Mosquitto)
- Mobile app or MQTT client (MQTTX, mosquitto_pub/sub)
- WiFi network
- Test automation tools (optional): Python, pytest-mqtt

---

## Test Suite 1: Device Registration Flow

### Test 1.1: Initial Device Setup

**Objective:** Verify device can be configured and registered via BLE

**Prerequisites:**
- Fresh device (factory reset)
- Mobile device with BLE capability
- WiFi network credentials
- MQTT broker credentials

**Procedure:**
1. Power on device
2. Verify BLE advertising starts (LED blinking)
3. Connect to device via BLE
4. Send WiFi credentials via BLE characteristic
5. Send MQTT broker credentials
6. Verify device connects to WiFi
7. Verify device connects to MQTT broker
8. Verify device publishes initial status message

**Expected Results:**
```json
{
  "device": "ABC123",
  "status": "online",
  "firmware": "12.0.0-complete",
  "wifi": {"rssi": -45},
  "mqtt": {"connected": true}
}
```

**Pass Criteria:**
- ✅ Device connects to WiFi within 30 seconds
- ✅ Device connects to MQTT within 10 seconds
- ✅ Initial status published within 5 seconds
- ✅ Device ID is unique and consistent

---

### Test 1.2: Device Re-registration

**Objective:** Verify device can be reconfigured

**Procedure:**
1. Trigger factory reset (hold Plus button 5s)
2. Verify all credentials are cleared
3. Verify device enters BLE provisioning mode
4. Re-provision with new credentials
5. Verify successful connection

**Expected Results:**
- Previous credentials not retained
- New credentials accepted
- Device successfully connects

**Pass Criteria:**
- ✅ Factory reset completes in <10 seconds
- ✅ All data cleared (verify via NVS dump)
- ✅ Re-provisioning successful

---

## Test Suite 2: Command Execution from App

### Test 2.1: Remote Dispense Command

**Objective:** Verify remote feeding command works end-to-end

**MQTT Command:**
```json
{
  "action": "dispense",
  "command_id": "cmd_001",
  "amount": 1400
}
```

**Procedure:**
1. Subscribe to device topics
2. Publish dispense command to `petfeeder/{device_id}/command`
3. Observe device behavior
4. Verify servo movement
5. Verify feeding event published
6. Verify command acknowledgment

**Expected Results:**
```json
// Command ACK
{
  "command_id": "cmd_001",
  "status": "received",
  "message": "Processing dispense command"
}

// Feeding Event
{
  "device": "ABC123",
  "type": "remote",
  "amount": 1400,
  "timestamp": "2025-11-17T10:30:00Z"
}
```

**Pass Criteria:**
- ✅ Servo dispenses for 1400ms
- ✅ ACK received within 500ms
- ✅ Feeding event published within 2s
- ✅ Food level updated correctly

---

### Test 2.2: Schedule Management Commands

**Objective:** Verify schedule creation, retrieval, and deletion

**Test Cases:**
1. **Create Schedule:**
   ```json
   {
     "action": "set_schedule",
     "schedules": [
       {"hour": 8, "minute": 0, "amount": 1400, "days": [1,2,3,4,5], "description": "Morning feeding"}
     ]
   }
   ```

2. **Get Schedule:**
   ```json
   {"action": "get_schedule"}
   ```

3. **Delete Schedule:**
   ```json
   {"action": "delete_schedule", "index": 0}
   ```

**Pass Criteria:**
- ✅ Schedule stored in NVS
- ✅ Schedule retrieval returns correct data
- ✅ Schedule deletion removes entry
- ✅ Day-of-week filtering works correctly

---

### Test 2.3: Food Level Management

**Objective:** Verify food level commands

**Test Cases:**
1. **Set Food Level:**
   ```json
   {"action": "set_food_level", "percentage": 100}
   ```

2. **Get Food Status:**
   ```json
   {"action": "get_food_status"}
   ```

3. **Set Alert Threshold:**
   ```json
   {"action": "set_food_threshold", "threshold": 15}
   ```

**Pass Criteria:**
- ✅ Food level updates persist across reboots
- ✅ Refill detection triggers on >20% increase
- ✅ Threshold configuration saves to NVS

---

## Test Suite 3: Data Synchronization

### Test 3.1: Status Publishing

**Objective:** Verify periodic status messages

**Procedure:**
1. Subscribe to `petfeeder/{device_id}/status`
2. Monitor for 2 minutes
3. Verify status messages arrive every 30 seconds

**Expected Frequency:** Every 30 seconds

**Pass Criteria:**
- ✅ Status messages arrive at correct interval
- ✅ All fields present and valid
- ✅ Timestamps accurate

---

### Test 3.2: Feeding History Sync

**Objective:** Verify feeding history synchronization

**Procedure:**
1. Perform multiple feedings (manual, scheduled, remote)
2. Wait for hourly sync
3. Verify history published to MQTT
4. Send `get_history` command
5. Verify response contains all events

**Pass Criteria:**
- ✅ All feeding events recorded
- ✅ Timestamps accurate
- ✅ Event types correct
- ✅ Circular buffer works (max 100 events)

---

### Test 3.3: Alert Delivery

**Objective:** Verify alerts are delivered reliably

**Test Cases:**
1. **Low Food Alert:**
   - Set food level to 5%
   - Verify alert published
   - Wait 24 hours (or modify interval)
   - Verify alert repeats

2. **Malfunction Alert:**
   - Simulate servo jam (block servo manually)
   - Attempt dispense
   - Verify malfunction alert published

3. **Refill Confirmation:**
   - Set food level from 5% to 100%
   - Verify refill confirmation published

**Pass Criteria:**
- ✅ Alerts published immediately (<1s)
- ✅ Alert format correct
- ✅ Severity levels appropriate
- ✅ Daily repetition works

---

## Test Suite 4: Offline/Online Transitions

### Test 4.1: WiFi Disconnection

**Objective:** Verify behavior during WiFi outage

**Procedure:**
1. Device connected and operational
2. Disable WiFi router/AP
3. Observe device behavior for 5 minutes
4. Perform manual feeding
5. Re-enable WiFi
6. Verify reconnection
7. Verify queued messages published

**Expected Behavior:**
- Device continues local operations
- Events queued in message buffer
- Automatic reconnection on WiFi restore
- Queued messages published in order

**Pass Criteria:**
- ✅ Local operations continue (buttons, schedules)
- ✅ Events queued (max 20 messages)
- ✅ Reconnection within 30s of WiFi restore
- ✅ All queued messages published

---

### Test 4.2: MQTT Broker Disconnection

**Objective:** Verify behavior during MQTT broker outage

**Procedure:**
1. Stop MQTT broker
2. Observe device reconnection attempts
3. Verify exponential backoff
4. Restart MQTT broker
5. Verify device reconnects

**Expected Reconnection Pattern:**
- Attempt 1: Immediate
- Attempt 2: 5s delay
- Attempt 3: 10s delay
- Attempt 4+: 30s delay

**Pass Criteria:**
- ✅ Reconnection attempts follow backoff
- ✅ Device doesn't spam connection attempts
- ✅ Successful reconnection on broker restore

---

### Test 4.3: Long-term Offline Operation

**Objective:** Verify device operates correctly while offline for extended period

**Procedure:**
1. Disconnect from WiFi
2. Run device offline for 24 hours
3. Verify scheduled feedings execute
4. Verify feeding history stored locally
5. Reconnect to WiFi
6. Verify data sync

**Pass Criteria:**
- ✅ All schedules execute on time
- ✅ Feeding history maintains accuracy
- ✅ RTC keeps accurate time
- ✅ Food level tracking continues
- ✅ Full sync on reconnection

---

## Test Suite 5: Load Testing

### Test 5.1: Concurrent Command Execution

**Objective:** Verify device handles multiple rapid commands

**Test Script (Python):**
```python
import paho.mqtt.client as mqtt
import json
import time

client = mqtt.Client()
client.connect("broker.hivemq.com", 1883)

device_id = "ABC123"
topic = f"petfeeder/{device_id}/command"

commands = [
    {"action": "status"},
    {"action": "get_schedule"},
    {"action": "get_food_status"},
    {"action": "get_history"},
]

# Send 10 commands rapidly
for i in range(10):
    for cmd in commands:
        cmd["command_id"] = f"load_{i}_{cmd['action']}"
        client.publish(topic, json.dumps(cmd))
        time.sleep(0.1)  # 100ms between commands

# Monitor responses
time.sleep(10)
```

**Pass Criteria:**
- ✅ All commands processed
- ✅ No commands dropped
- ✅ Responses arrive in order
- ✅ No device crashes or resets

---

### Test 5.2: Long-Duration Stability Test

**Objective:** Verify device stability over 7 days

**Monitoring:**
- Uptime
- Memory usage
- WiFi disconnections
- MQTT reconnections
- Scheduled feeding accuracy
- Watchdog resets

**Pass Criteria:**
- ✅ No watchdog resets
- ✅ No memory leaks
- ✅ All scheduled feedings execute
- ✅ <5 WiFi disconnections per day
- ✅ Feeding time accuracy ±1 minute

---

### Test 5.3: Message Rate Limits

**Objective:** Verify device handles message floods

**Procedure:**
1. Send 100 MQTT messages in 10 seconds
2. Monitor device response
3. Verify no crashes
4. Verify watchdog doesn't trigger

**Pass Criteria:**
- ✅ Device remains responsive
- ✅ No watchdog resets
- ✅ Graceful handling of flood
- ✅ Important commands still processed

---

## Test Suite 6: Power Management

### Test 6.1: Low Power Mode

**Objective:** Verify low power mode functionality

**Procedure:**
1. Enter low power mode via command
2. Measure current consumption
3. Verify CPU frequency reduced
4. Verify WiFi power save enabled
5. Exit low power mode
6. Verify normal operation resumes

**Expected Power Reduction:** ~40%

**Pass Criteria:**
- ✅ Power consumption reduced
- ✅ Device still responsive
- ✅ Scheduled feedings execute
- ✅ Exit to normal mode works

---

### Test 6.2: Battery Backup (RTC)

**Objective:** Verify RTC maintains time during power loss

**Procedure:**
1. Ensure RTC battery installed
2. Set current time
3. Disconnect power
4. Wait 1 hour
5. Reconnect power
6. Verify time accurate

**Pass Criteria:**
- ✅ Time accurate within 5 seconds
- ✅ Schedules remain valid
- ✅ Feeding history timestamps correct

---

## Test Suite 7: OTA Updates

### Test 7.1: Successful OTA Update

**Objective:** Verify OTA firmware update process

**Procedure:**
1. Host new firmware on web server
2. Send OTA command with URL and MD5
3. Monitor update progress
4. Verify device reboots
5. Verify new firmware version

**MQTT Command:**
```json
{
  "action": "firmware_update",
  "url": "http://example.com/firmware.bin",
  "md5": "abc123def456..."
}
```

**Pass Criteria:**
- ✅ Update downloads successfully
- ✅ MD5 verification passes
- ✅ Device reboots automatically
- ✅ New firmware version reported

---

### Test 7.2: Failed OTA Update

**Objective:** Verify device handles failed OTA gracefully

**Test Cases:**
1. Invalid URL
2. Invalid MD5
3. Corrupted firmware file
4. Network interruption during download

**Expected Behavior:**
- Error alert published
- Device remains on old firmware
- Normal operation continues

**Pass Criteria:**
- ✅ No brick/corruption
- ✅ Error logged
- ✅ Alert published
- ✅ Rollback to previous firmware

---

## Test Suite 8: Security Testing

### Test 8.1: TLS/mTLS Connection

**Objective:** Verify secure MQTT connection

**Procedure:**
1. Configure broker for TLS
2. Verify device uses TLS
3. Test with invalid certificate
4. Verify connection fails
5. Test with valid certificate
6. Verify connection succeeds

**Pass Criteria:**
- ✅ TLS connection established
- ✅ Certificate validation works
- ✅ Invalid certs rejected

---

### Test 8.2: Authentication Logging

**Objective:** Verify authentication attempts are logged

**Procedure:**
1. Subscribe to auth topic
2. Perform various operations
3. Verify auth logs published
4. Check for security events

**Pass Criteria:**
- ✅ All auth events logged
- ✅ Timestamps accurate
- ✅ Success/failure tracked

---

## Test Automation

### Recommended Tools

1. **MQTT Testing:**
   - MQTTX (GUI client)
   - mosquitto_pub/sub (CLI)
   - Python paho-mqtt library

2. **Load Testing:**
   - JMeter with MQTT plugin
   - Custom Python scripts

3. **Monitoring:**
   - MQTT broker logs
   - Serial monitor for device logs
   - Grafana + InfluxDB for metrics

### Sample Test Automation Script

```python
#!/usr/bin/env python3
"""
PetFeeder Integration Test Suite
Automated testing for IOT-020
"""

import paho.mqtt.client as mqtt
import json
import time
import logging

logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

class PetFeederIntegrationTest:
    def __init__(self, device_id, broker, port=1883):
        self.device_id = device_id
        self.client = mqtt.Client()
        self.client.on_message = self.on_message
        self.client.connect(broker, port)
        self.client.subscribe(f"petfeeder/{device_id}/#")
        self.client.loop_start()

        self.responses = []
        self.test_results = {}

    def on_message(self, client, userdata, msg):
        payload = json.loads(msg.payload.decode())
        self.responses.append({
            "topic": msg.topic,
            "payload": payload,
            "timestamp": time.time()
        })
        logger.info(f"Received: {msg.topic}")

    def send_command(self, action, **kwargs):
        cmd = {"action": action, **kwargs}
        topic = f"petfeeder/{self.device_id}/command"
        self.client.publish(topic, json.dumps(cmd))
        logger.info(f"Sent command: {action}")
        time.sleep(1)  # Wait for response

    def test_dispense(self):
        logger.info("Testing remote dispense...")
        self.send_command("dispense", amount=1400, command_id="test_dispense")
        # Verify response in self.responses
        # Add assertions here
        return True

    def test_schedule_management(self):
        logger.info("Testing schedule management...")
        self.send_command("set_schedule", schedules=[
            {"hour": 8, "minute": 0, "amount": 1400, "days": [1,2,3,4,5]}
        ])
        time.sleep(1)
        self.send_command("get_schedule")
        # Verify responses
        return True

    def run_all_tests(self):
        tests = [
            ("Dispense Command", self.test_dispense),
            ("Schedule Management", self.test_schedule_management),
        ]

        for test_name, test_func in tests:
            try:
                result = test_func()
                self.test_results[test_name] = "PASS" if result else "FAIL"
                logger.info(f"{test_name}: {'PASS' if result else 'FAIL'}")
            except Exception as e:
                self.test_results[test_name] = f"ERROR: {e}"
                logger.error(f"{test_name}: ERROR - {e}")

        return self.test_results

if __name__ == "__main__":
    tester = PetFeederIntegrationTest(
        device_id="ABC123",
        broker="broker.hivemq.com"
    )

    results = tester.run_all_tests()

    print("\n=== Test Results ===")
    for test, result in results.items():
        print(f"{test}: {result}")
```

---

## Continuous Integration

### Recommended CI/CD Pipeline

1. **Build Stage:**
   - Compile firmware
   - Run unit tests
   - Static analysis

2. **Test Stage:**
   - Deploy to test device
   - Run integration tests
   - Collect logs

3. **Deploy Stage:**
   - Package firmware
   - Generate OTA update
   - Publish to release channel

### GitHub Actions Example

```yaml
name: PetFeeder CI/CD

on: [push, pull_request]

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v2
      - name: Setup Arduino CLI
        run: |
          curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
      - name: Compile Firmware
        run: |
          arduino-cli compile --fqbn esp32:esp32:nano32 IOT/code/IOT-014_to_020_complete.ino
      - name: Run Unit Tests
        run: |
          # Upload and run unit tests
          # Collect results

  test:
    needs: build
    runs-on: ubuntu-latest
    steps:
      - name: Run Integration Tests
        run: |
          python IOT/tests/integration_tests.py
```

---

## Conclusion

This integration testing guide covers all critical paths for the PetFeeder system. Regular execution of these tests ensures:

- ✅ Reliable device registration
- ✅ Robust command execution
- ✅ Accurate data synchronization
- ✅ Resilient offline operation
- ✅ Timely alert delivery
- ✅ Stable long-term operation

**Testing Frequency:**
- Unit tests: Every build
- Integration tests: Daily
- Load tests: Weekly
- Long-duration tests: Monthly

For issues or questions, refer to the project documentation or create an issue in the GitHub repository.
