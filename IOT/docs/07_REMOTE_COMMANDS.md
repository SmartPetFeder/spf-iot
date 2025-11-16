# Remote Commands Handler (IOT-009)

## Overview

IOT-009 extends the secure PetFeeder firmware (v6.0.0) with comprehensive remote command handling capabilities. This implementation builds on the **HiveMQ Cloud** authentication system from v6.0.0 and adds:

- **Schedule Management**: Create, update, and delete feeding schedules (up to 10)
- **Serving Size Adjustment**: Remote control of portion sizes
- **OTA Firmware Updates**: Over-the-air update capability
- **Command Acknowledgments**: Confirmation and result reporting
- **Enhanced Error Handling**: Graceful handling of malformed commands
- **Time Macro Fix**: Renamed time constants to avoid struct conflicts

## Update Notes (v7.0.0-hivemq-cloud)

### Authentication
- Uses **HiveMQ Cloud** with TLS + username/password (not mTLS)
- Only CA certificate needed (ISRG Root X1)
- No device certificates required
- See [06_DEVICE_AUTH_SECURITY.md](06_DEVICE_AUTH_SECURITY.md) for setup

### Code Improvements
- Fixed compilation error: Renamed `second`/`minute`/`hour` macros to `SECOND_MS`/`MINUTE_MS`/`HOUR_MS`
- Resolved conflict with `Schedule` struct members
- Updated BLE UUIDs to valid hex values
- Added `publishAuthEvent()` for detailed auth logging

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Mobile App / Backend                     │
└─────────────────────────────────────────────────────────────┘
                           ↓ MQTT (TLS)
                    petfeeder/{device_id}/command
                           ↓
┌─────────────────────────────────────────────────────────────┐
│                     PetFeeder Device                         │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Command Processor                                     │  │
│  │  • Parse JSON                                          │  │
│  │  • Validate parameters                                 │  │
│  │  • Execute action                                      │  │
│  │  • Send acknowledgment                                 │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Command Handlers                                      │  │
│  │  • dispense()                                          │  │
│  │  • set_schedule()                                      │  │
│  │  • adjust_serving()                                    │  │
│  │  • firmware_update()                                   │  │
│  │  • get_schedule()                                      │  │
│  │  • delete_schedule()                                   │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Response Publisher                                    │  │
│  │  • Command acknowledgment                              │  │
│  │  • Execution result                                    │  │
│  │  • Error messages                                      │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
                           ↓ MQTT (TLS)
              petfeeder/{device_id}/command/ack
              petfeeder/{device_id}/command/result
                           ↓
┌─────────────────────────────────────────────────────────────┐
│                     Mobile App / Backend                     │
└─────────────────────────────────────────────────────────────┘
```

## Acceptance Criteria Status

All IOT-009 acceptance criteria have been implemented:

- ✅ **Parse JSON commands from MQTT**: Full JSON parsing with error handling
- ✅ **Implement manual dispense command**: Remote feeding with amount parameter
- ✅ **Implement schedule update command**: CRUD operations for schedules
- ✅ **Implement serving size adjustment command**: Increment/decrement portions
- ✅ **Implement firmware update trigger**: OTA updates via HTTP/HTTPS
- ✅ **Send command acknowledgment**: Immediate ACK + result publishing
- ✅ **Handle malformed commands gracefully**: Validation and error messages

## Supported Commands

### 1. Manual Dispense

Trigger immediate food dispensing with optional custom amount.

**Command:**
```json
{
  "command_id": "cmd_12345",
  "action": "dispense",
  "amount": 1400
}
```

**Parameters:**
- `command_id` (string, optional): Unique identifier for tracking
- `action` (string, required): "dispense"
- `amount` (integer, optional): Dispensing duration in ms (default: servingTime)

**Response (ACK):**
```json
{
  "command_id": "cmd_12345",
  "status": "received",
  "timestamp": "2024-11-13T10:30:00Z"
}
```

**Response (Result):**
```json
{
  "command_id": "cmd_12345",
  "status": "success",
  "result": {
    "amount_dispensed": 1400,
    "feeding_type": "remote",
    "total_feedings": 42
  },
  "timestamp": "2024-11-13T10:30:05Z"
}
```

**Example (HiveMQ Cloud):**
```bash
# Using mosquitto_pub with username/password
mosquitto_pub -h xxxxxx.s1.eu.hivemq.cloud -p 8883 \
  --cafile /etc/ssl/certs/ca-certificates.crt \
  -u "petfeeder-cindy" \
  -P "Petfeeder1" \
  -t "petfeeder/AABBCCDDEEFF/command" \
  -m '{"action":"dispense","amount":1400,"command_id":"cmd_001"}'
```

**Example (Python with HiveMQ Cloud):**
```python
import paho.mqtt.publish as publish
import json

publish.single(
    "petfeeder/AABBCCDDEEFF/command",
    payload=json.dumps({"action":"dispense","amount":1400}),
    hostname="xxxxxx.s1.eu.hivemq.cloud",
    port=8883,
    auth={"username": "petfeeder-cindy", "password": "Petfeeder1"},
    tls={"ca_certs": None}  # Uses system CA certificates
)
```

### 2. Set Schedule

Create or update a feeding schedule.

**Command:**
```json
{
  "command_id": "cmd_12346",
  "action": "set_schedule",
  "schedules": [
    {
      "hour": 8,
      "minute": 0,
      "amount": 1400,
      "description": "Morning feeding"
    },
    {
      "hour": 18,
      "minute": 0,
      "amount": 1400,
      "description": "Evening feeding"
    }
  ]
}
```

**Parameters:**
- `command_id` (string, optional): Unique identifier
- `action` (string, required): "set_schedule"
- `schedules` (array, required): Array of schedule objects
  - `hour` (integer, required): Hour in 24-hour format (0-23)
  - `minute` (integer, required): Minute (0-59)
  - `amount` (integer, required): Dispensing duration in ms
  - `description` (string, optional): Human-readable description

**Response:**
```json
{
  "command_id": "cmd_12346",
  "status": "success",
  "result": {
    "schedules_added": 2,
    "total_schedules": 2
  },
  "timestamp": "2024-11-13T10:31:00Z"
}
```

**Example (Python with HiveMQ Cloud):**
```python
import paho.mqtt.publish as publish
import json

command = {
    "action": "set_schedule",
    "command_id": "sched_001",
    "schedules": [
        {"hour": 8, "minute": 0, "amount": 1400, "description": "Breakfast"},
        {"hour": 12, "minute": 0, "amount": 1000, "description": "Lunch"},
        {"hour": 18, "minute": 0, "amount": 1400, "description": "Dinner"}
    ]
}

publish.single(
    "petfeeder/AABBCCDDEEFF/command",
    payload=json.dumps(command),
    hostname="xxxxxx.s1.eu.hivemq.cloud",
    port=8883,
    auth={"username": "petfeeder-cindy", "password": "Petfeeder1"},
    tls={"ca_certs": None}  # Uses system CA certificates
)
```

### 3. Get Schedule

Retrieve current feeding schedules.

**Command:**
```json
{
  "command_id": "cmd_12347",
  "action": "get_schedule"
}
```

**Response:**
```json
{
  "command_id": "cmd_12347",
  "status": "success",
  "result": {
    "schedule_count": 2,
    "schedules": [
      {
        "index": 0,
        "enabled": true,
        "hour": 8,
        "minute": 0,
        "amount": 1400,
        "description": "Morning feeding"
      },
      {
        "index": 1,
        "enabled": true,
        "hour": 18,
        "minute": 0,
        "amount": 1400,
        "description": "Evening feeding"
      }
    ]
  },
  "timestamp": "2024-11-13T10:32:00Z"
}
```

### 4. Delete Schedule

Remove a specific feeding schedule by index.

**Command:**
```json
{
  "command_id": "cmd_12348",
  "action": "delete_schedule",
  "index": 1
}
```

**Parameters:**
- `command_id` (string, optional): Unique identifier
- `action` (string, required): "delete_schedule"
- `index` (integer, required): Schedule index to delete (0-based)

**Response:**
```json
{
  "command_id": "cmd_12348",
  "status": "success",
  "result": {
    "deleted_index": 1,
    "remaining_schedules": 1
  },
  "timestamp": "2024-11-13T10:33:00Z"
}
```

### 5. Adjust Serving Size

Modify the default serving size.

**Command (Increment):**
```json
{
  "command_id": "cmd_12349",
  "action": "adjust_serving",
  "delta": 150
}
```

**Command (Decrement):**
```json
{
  "command_id": "cmd_12350",
  "action": "adjust_serving",
  "delta": -150
}
```

**Parameters:**
- `command_id` (string, optional): Unique identifier
- `action` (string, required): "adjust_serving"
- `delta` (integer, required): Amount to add/subtract from serving time (ms)

**Response:**
```json
{
  "command_id": "cmd_12349",
  "status": "success",
  "result": {
    "previous_serving": 1400,
    "new_serving": 1550,
    "delta": 150
  },
  "timestamp": "2024-11-13T10:34:00Z"
}
```

**Constraints:**
- Minimum serving time: 300ms
- Maximum serving time: 5000ms
- Values outside range are clamped

### 6. Firmware Update

Trigger an over-the-air firmware update.

**Command:**
```json
{
  "command_id": "cmd_12351",
  "action": "firmware_update",
  "url": "https://example.com/firmware/petfeeder_v7.1.0.bin"
}
```

**Parameters:**
- `command_id` (string, optional): Unique identifier
- `action` (string, required): "firmware_update"
- `url` (string, required): HTTP/HTTPS URL to firmware binary

**Response (ACK):**
```json
{
  "command_id": "cmd_12351",
  "status": "received",
  "message": "OTA update initiated",
  "timestamp": "2024-11-13T10:35:00Z"
}
```

**Status Updates:**
Device publishes progress to `petfeeder/{device_id}/alert`:
```json
{
  "type": "info",
  "message": "OTA update started",
  "timestamp": "2024-11-13T10:35:01Z"
}
```

```json
{
  "type": "info",
  "message": "OTA update completed, rebooting...",
  "timestamp": "2024-11-13T10:35:45Z"
}
```

**Security Notes:**
- Use HTTPS URLs for production
- Verify firmware signatures before applying
- Device will reboot after successful update
- Failed updates do not brick the device

### 7. Reboot Device

Restart the ESP32.

**Command:**
```json
{
  "command_id": "cmd_12352",
  "action": "reboot"
}
```

**Response:**
```json
{
  "command_id": "cmd_12352",
  "status": "success",
  "message": "Rebooting in 5 seconds",
  "timestamp": "2024-11-13T10:36:00Z"
}
```

### 8. Request Status

Get immediate status update.

**Command:**
```json
{
  "command_id": "cmd_12353",
  "action": "status"
}
```

**Response:**
Published to `petfeeder/{device_id}/status` (standard status message with all device info).

## Implementation Details

### Command Flow

1. **Receive**: MQTT message arrives on `petfeeder/{device_id}/command`
2. **Parse**: Extract JSON and validate structure
3. **Acknowledge**: Send immediate ACK to `petfeeder/{device_id}/command/ack`
4. **Validate**: Check parameters and permissions
5. **Execute**: Run command handler
6. **Result**: Publish result to `petfeeder/{device_id}/command/result`
7. **Log**: Store in command history

### Code Structure (Key Additions to Version 6)

```cpp
// Schedule storage
#define MAX_SCHEDULES 10
struct Schedule {
    bool enabled;
    int hour;
    int minute;
    int amount;
    String description;
};
Schedule schedules[MAX_SCHEDULES];
int scheduleCount = 0;

// Command acknowledgment
struct CommandLog {
    unsigned long timestamp;
    String command;
    String status;
    String message;
    String commandId;
};

// Enhanced MQTT callback
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    // Parse JSON
    StaticJsonDocument<1024> doc;
    deserializeJson(doc, payload, length);

    String action = doc["action"] | "";
    String commandId = doc["command_id"] | "";

    // Send immediate ACK
    sendCommandAck(commandId, "received", "Processing");

    // Route to handler
    if (action == "dispense") {
        handleDispenseCommand(doc, commandId);
    } else if (action == "set_schedule") {
        handleSetScheduleCommand(doc, commandId);
    } else if (action == "adjust_serving") {
        handleAdjustServingCommand(doc, commandId);
    } else if (action == "firmware_update") {
        handleFirmwareUpdateCommand(doc, commandId);
    }
    // ... etc
}

// Command acknowledgment
void sendCommandAck(String commandId, String status, String message) {
    StaticJsonDocument<256> doc;
    doc["command_id"] = commandId;
    doc["status"] = status;
    doc["message"] = message;
    doc["timestamp"] = getISOTimeString();

    String payload;
    serializeJson(doc, payload);
    mqttClient.publish(topicCommandAck.c_str(), payload.c_str());
}

// Command result
void sendCommandResult(String commandId, String status, JsonObject result) {
    StaticJsonDocument<512> doc;
    doc["command_id"] = commandId;
    doc["status"] = status;
    doc["result"] = result;
    doc["timestamp"] = getISOTimeString();

    String payload;
    serializeJson(doc, payload);
    mqttClient.publish(topicCommandResult.c_str(), payload.c_str());
}
```

### Schedule Management

Schedules are stored in NVS (Non-Volatile Storage) using Preferences library:

```cpp
void loadSchedules() {
    scheduleCount = preferences.getInt("schedule_count", 0);
    for (int i = 0; i < scheduleCount; i++) {
        String prefix = "sch_" + String(i) + "_";
        schedules[i].hour = preferences.getInt((prefix + "h").c_str(), 0);
        schedules[i].minute = preferences.getInt((prefix + "m").c_str(), 0);
        schedules[i].amount = preferences.getInt((prefix + "a").c_str(), servingTime);
        schedules[i].description = preferences.getString((prefix + "d").c_str(), "");
    }
}

void checkSchedules() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) return;

    int currentHour = timeinfo.tm_hour;
    int currentMinute = timeinfo.tm_min;

    for (int i = 0; i < scheduleCount; i++) {
        if (schedules[i].hour == currentHour &&
            schedules[i].minute == currentMinute) {
            executeScheduledFeeding(i);
        }
    }
}
```

### OTA Updates

Two methods supported:

**1. Arduino OTA (network):**
```cpp
ArduinoOTA.setHostname(deviceName.c_str());
ArduinoOTA.setPassword("petfeeder");
ArduinoOTA.begin();

// In loop()
ArduinoOTA.handle();
```

**2. HTTP OTA (URL-based):**
```cpp
void startOTAUpdate(String url) {
    WiFiClient client;
    HTTPUpdate httpUpdate;
    t_httpUpdate_return ret = httpUpdate.update(client, url);

    if (ret == HTTP_UPDATE_OK) {
        ESP.restart();
    }
}
```

## Error Handling

### Malformed JSON

**Invalid JSON:**
```json
{invalid json}
```

**Response:**
```json
{
  "status": "error",
  "message": "Invalid JSON format",
  "timestamp": "2024-11-13T10:40:00Z"
}
```

### Missing Required Parameters

**Command:**
```json
{
  "action": "dispense"
  // missing amount is OK (uses default)
}
```

**Command:**
```json
{
  "action": "set_schedule"
  // missing schedules array - ERROR
}
```

**Response:**
```json
{
  "command_id": "",
  "status": "error",
  "message": "Missing required parameter: schedules",
  "timestamp": "2024-11-13T10:41:00Z"
}
```

### Invalid Parameters

**Command:**
```json
{
  "action": "adjust_serving",
  "delta": 10000  // Too large
}
```

**Response:**
```json
{
  "command_id": "",
  "status": "error",
  "message": "Serving time exceeds maximum (5000ms)",
  "timestamp": "2024-11-13T10:42:00Z"
}
```

### Unknown Command

**Command:**
```json
{
  "action": "invalid_command"
}
```

**Response:**
```json
{
  "status": "error",
  "message": "Unknown action: invalid_command",
  "timestamp": "2024-11-13T10:43:00Z"
}
```

## Web Interface Extensions

New endpoints added to web server:

### `/schedules` - Schedule Management

HTML interface for viewing and managing schedules.

**Features:**
- List all schedules
- Add new schedule
- Edit existing schedule
- Delete schedule
- Enable/disable schedule

### `/commands` - Command History

View recent command execution history.

**Display:**
- Last 20 commands
- Execution status
- Timestamps
- Error messages

## Testing

### Manual Testing

```bash
# Set up test environment
export DEVICE_ID="AABBCCDDEEFF"
export BROKER="broker.example.com"
export TOPIC="petfeeder/$DEVICE_ID/command"

# Test dispense
mosquitto_pub -h $BROKER -p 8883 \
  --cafile root_ca.pem \
  --cert device_cert.pem \
  --key device_key.pem \
  -t $TOPIC \
  -m '{"action":"dispense","amount":1000,"command_id":"test_001"}'

# Test schedule
mosquitto_pub -h $BROKER -p 8883 \
  --cafile root_ca.pem \
  --cert device_cert.pem \
  --key device_key.pem \
  -t $TOPIC \
  -m '{"action":"set_schedule","schedules":[{"hour":9,"minute":0,"amount":1400,"description":"Test"}],"command_id":"test_002"}'

# Test serving adjustment
mosquitto_pub -h $BROKER -p 8883 \
  --cafile root_ca.pem \
  --cert device_cert.pem \
  --key device_key.pem \
  -t $TOPIC \
  -m '{"action":"adjust_serving","delta":150,"command_id":"test_003"}'

# Subscribe to responses
mosquitto_sub -h $BROKER -p 8883 \
  --cafile root_ca.pem \
  --cert device_cert.pem \
  --key device_key.pem \
  -t "petfeeder/$DEVICE_ID/command/#" \
  -v
```

### Automated Testing

```python
import paho.mqtt.client as mqtt
import json
import time

class PetFeederTester:
    def __init__(self, broker, device_id):
        self.broker = broker
        self.device_id = device_id
        self.client = mqtt.Client()
        self.client.tls_set(
            ca_certs="root_ca.pem",
            certfile="device_cert.pem",
            keyfile="device_key.pem"
        )
        self.responses = []

    def on_message(self, client, userdata, msg):
        self.responses.append(json.loads(msg.payload))

    def send_command(self, action, **params):
        command = {"action": action, **params}
        topic = f"petfeeder/{self.device_id}/command"
        self.client.publish(topic, json.dumps(command))
        time.sleep(2)  # Wait for response

    def test_dispense(self):
        self.send_command("dispense", amount=1000, command_id="auto_test_001")
        assert self.responses[-1]["status"] == "success"

    def test_schedule(self):
        self.send_command(
            "set_schedule",
            schedules=[{"hour": 10, "minute": 0, "amount": 1400}],
            command_id="auto_test_002"
        )
        assert self.responses[-1]["status"] == "success"

    def run_all_tests(self):
        self.client.connect(self.broker, 8883)
        self.client.subscribe(f"petfeeder/{self.device_id}/command/#")
        self.client.on_message = self.on_message
        self.client.loop_start()

        self.test_dispense()
        self.test_schedule()

        self.client.loop_stop()
        print("All tests passed!")

# Run tests
tester = PetFeederTester("broker.example.com", "AABBCCDDEEFF")
tester.run_all_tests()
```

## Performance Considerations

### Command Processing Time

- JSON parsing: ~5-10ms
- Command execution: 50-3000ms (depends on action)
- Response publishing: ~10-20ms

### Memory Usage

- Schedule storage: ~50 bytes per schedule (max 10 = 500 bytes)
- Command history: ~100 bytes per entry (max 20 = 2KB)
- JSON buffer: 1KB for incoming commands
- Total additional RAM: ~4KB

### MQTT QoS Recommendations

- Commands: QoS 1 (at least once delivery)
- Acknowledgments: QoS 0 (fire and forget)
- Results: QoS 1 (ensure delivery)

## Security Considerations

### Command Authentication

All commands must come through authenticated MQTT connection:
- mTLS certificate validation
- Device-specific topic restriction
- Optional command signing (future enhancement)

### Command Authorization

Implement topic-based access control in MQTT broker:

```
# Allow device to receive commands
petfeeder/+/command READ

# Allow device to publish results
petfeeder/+/command/ack WRITE
petfeeder/+/command/result WRITE

# Deny direct status updates from external sources
petfeeder/+/status DENY (for external clients)
```

### Rate Limiting

Protect against command flooding:

```cpp
unsigned long lastCommandTime = 0;
const unsigned long minCommandInterval = 1000;  // 1 second

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (millis() - lastCommandTime < minCommandInterval) {
        publishAlert("warning", "Command rate limit exceeded");
        return;
    }
    lastCommandTime = millis();
    // Process command...
}
```

### Input Validation

All parameters are validated:

```cpp
// Validate serving time
if (amount < minServing || amount > 5000) {
    sendCommandResult(commandId, "error", "Invalid amount");
    return;
}

// Validate schedule time
if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
    sendCommandResult(commandId, "error", "Invalid time");
    return;
}

// Validate URL for OTA
if (!url.startsWith("http://") && !url.startsWith("https://")) {
    sendCommandResult(commandId, "error", "Invalid URL scheme");
    return;
}
```

## Migration from Version 6

To upgrade from version 6 to version 7:

1. **Backup current configuration**
2. **Upload new firmware**
3. **Existing settings preserved**:
   - WiFi credentials
   - MQTT configuration
   - Certificates
   - Serving time
4. **New features available immediately**:
   - Schedule commands
   - OTA updates
   - Command acknowledgments

No breaking changes to existing MQTT topics or commands.

## Troubleshooting

### Commands Not Executing

**Check:**
- MQTT connection status
- Topic subscription confirmed
- JSON format valid
- Parameters within valid ranges

**Debug:**
```bash
# Monitor serial output
screen /dev/ttyUSB0 115200

# Subscribe to all device topics
mosquitto_sub -h broker.example.com -p 8883 \
  --cafile root_ca.pem \
  --cert device_cert.pem \
  --key device_key.pem \
  -t "petfeeder/AABBCCDDEEFF/#" \
  -v
```

### Schedules Not Triggering

**Check:**
- NTP time synchronized (web interface shows correct time)
- Schedule times in correct timezone
- Schedule enabled flag set to true
- Device not offline during scheduled time

**Verify:**
```json
// Get current schedules
{"action":"get_schedule","command_id":"debug_001"}

// Check device time in status message
{"action":"status"}
```

### OTA Update Fails

**Common Issues:**
- Insufficient flash space
- Network timeout
- Invalid firmware binary
- URL inaccessible

**Solutions:**
- Verify firmware size < available flash
- Use reliable HTTPS hosting
- Test URL accessibility
- Check device logs

## Future Enhancements

Potential additions for IOT-010 and beyond:

1. **Conditional Schedules**:
   - Day-of-week specific schedules
   - Holiday override rules
   - Vacation mode

2. **Advanced Commands**:
   - Batch command execution
   - Conditional commands (if/then)
   - Command queuing and scheduling

3. **Enhanced Security**:
   - Command signing with HMAC
   - Replay attack prevention
   - Command encryption beyond TLS

4. **Monitoring**:
   - Command execution metrics
   - Performance analytics
   - Failure pattern detection

## Resources

- [ArduinoJson Documentation](https://arduinojson.org/)
- [ArduinoOTA Library](https://github.com/esp8266/Arduino/tree/master/libraries/ArduinoOTA)
- [ESP32 Preferences](https://github.com/espressif/arduino-esp32/tree/master/libraries/Preferences)
- [MQTT Best Practices](https://www.hivemq.com/mqtt-essentials/)

## Support

For command-related issues:
1. Check serial monitor output
2. Verify command format in this document
3. Test with mosquitto_pub first
4. Review `/commands` page for history
5. Open GitHub issue with command logs

---

**Document Version**: 2.0
**Last Updated**: 2024-11-16
**Firmware Version**: 7.0.0-hivemq-cloud
**Task**: IOT-009
**MQTT Broker**: HiveMQ Cloud (TLS + username/password)
**Based On**: 6.0.0-hivemq-cloud
