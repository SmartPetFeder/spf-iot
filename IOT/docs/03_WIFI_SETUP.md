# WiFi Setup Guide - PetFeeder Arduino Nano ESP32

## Overview

This guide explains how to add WiFi connectivity to your PetFeeder, enabling:
- **Remote monitoring** via web browser
- **Remote control** from any device on your network
- **Time synchronization** with NTP servers
- **Statistics tracking** (total feedings, manual/auto counts)
- **REST API** for future mobile app integration

## Prerequisites

Before starting, ensure you have:
- ✅ Completed basic hardware setup (servo and buttons working)
- ✅ Arduino IDE installed with ESP32 board support
- ✅ ESP32Servo library installed
- ✅ Your WiFi network name (SSID) and password
- ✅ 2.4GHz WiFi network (ESP32 doesn't support 5GHz)

## Installation Steps

### Step 1: Create Configuration File

1. Navigate to `IOT/code/` directory
2. You'll find two files:
   - `config.h.template` - Template with placeholders
   - `config.h` - Your actual credentials (not tracked by git)

3. Open `config.h` and edit these lines:

```cpp
#define WIFI_SSID     "YourNetworkName"     // Your WiFi name
#define WIFI_PASSWORD "YourWiFiPassword"    // Your WiFi password
```

**Example:**
```cpp
#define WIFI_SSID     "HomeNetwork"
#define WIFI_PASSWORD "MySecurePassword123"
```

**Security Note:**
- ⚠️ Never share your `config.h` file
- ⚠️ Never commit it to public repositories
- ✅ It's already added to `.gitignore` for safety

### Step 2: Upload WiFi-Enabled Code

1. Open Arduino IDE
2. Open `IOT/code/petfeeder_wifi.ino`
3. Verify `config.h` is in the same folder
4. Select **Board: Arduino Nano ESP32**
5. Select your **Port**
6. Click **Upload** (→)

### Step 3: Monitor Connection

1. Open **Serial Monitor** (Tools > Serial Monitor)
2. Set baud rate to **115200**
3. Reset the board

You should see:

```
========================================
PetFeeder - Arduino Nano ESP32 WiFi
========================================
Device ID: A1B2C3D4E5F6

>>> Connecting to WiFi...
Connecting to WiFi: YourNetworkName
.....
✓ WiFi connected!
IP address: 192.168.1.100
Signal strength (RSSI): -45 dBm

>>> Synchronizing time with NTP...
>>> Web server started
>>> Access at: http://192.168.1.100
```

**Note the IP address** - you'll use it to access the web interface!

## Using the Web Interface

### Accessing the Control Panel

1. Open a web browser on any device on the same network
2. Navigate to the IP address shown in Serial Monitor
   - Example: `http://192.168.1.100`

### Features Available

#### Dashboard View
- **Device Information**
  - Device ID (MAC-based unique identifier)
  - Current time (from NTP)
  - WiFi signal strength
  - System uptime
  - Time since last feeding

- **Statistics**
  - Total feedings counter
  - Manual feedings (button/web triggered)
  - Auto feedings (12-hour timer)
  - Current serving time setting

- **Controls**
  - **Dispense Food Now** button - Trigger feeding remotely
  - **Refresh** button - Update status

#### Auto-Refresh
- Page automatically refreshes every 30 seconds
- Shows real-time status

## REST API Endpoints

Your PetFeeder exposes several API endpoints for integration:

### GET `/status` - Device Status (JSON)

Returns current device status as JSON

**Example Request:**
```bash
curl http://192.168.1.100/status
```

**Example Response:**
```json
{
  "deviceId": "A1B2C3D4E5F6",
  "uptime": 3600,
  "wifiRSSI": -45,
  "servingTime": 1400,
  "lastFeeding": 120,
  "totalFeedings": 15,
  "manualFeedings": 10,
  "autoFeedings": 5,
  "time": "2025-11-13 14:30:00"
}
```

### GET `/dispense` - Trigger Feeding

Triggers immediate food dispensing

**Example Request:**
```bash
curl http://192.168.1.100/dispense
```

**Example Response:**
```
Dispensing food...
```

### GET `/config?servingTime=VALUE` - Update Configuration

Updates serving time (300-5000ms range)

**Example Request:**
```bash
curl "http://192.168.1.100/config?servingTime=1600"
```

**Example Response:**
```
Configuration updated
```

## WiFi Features Explained

### 1. Auto-Reconnection

The PetFeeder monitors WiFi connection every 30 seconds:
- Detects disconnections automatically
- Attempts reconnection up to 5 times
- Falls back to offline mode if connection fails
- Physical buttons always work regardless of WiFi status

**Serial Monitor Output:**
```
⚠ WiFi disconnected! Attempting to reconnect...
>>> Multiple WiFi failures, attempting full reconnect...
✓ WiFi reconnected!
```

### 2. NTP Time Synchronization

Automatically syncs time with internet time servers:
- Uses `pool.ntp.org` by default
- Syncs on startup
- Maintains accurate timestamps
- Configurable timezone offset

**Configure Timezone (in config.h):**
```cpp
// EST (UTC-5)
#define TIMEZONE_OFFSET -18000

// PST (UTC-8)
#define TIMEZONE_OFFSET -28800

// CET (UTC+1)
#define TIMEZONE_OFFSET 3600
```

### 3. LED Status Indicators

The built-in LED provides visual feedback:

| Pattern | Meaning |
|---------|---------|
| Rapid blink during startup | Connecting to WiFi |
| 3 slow blinks | WiFi connected successfully |
| 5 fast blinks | WiFi connection failed |
| Solid during operation | Food dispensing |

### 4. Statistics Tracking

Tracks usage statistics:
- **Total Feedings** - All dispensing events
- **Manual Feedings** - Button press + web interface triggers
- **Auto Feedings** - Automatic 12-hour timer
- **Uptime** - Time since last restart
- **Last Feeding** - Seconds since last dispense

## Troubleshooting

### WiFi Connection Issues

**Symptom:** Can't connect to WiFi

**Solutions:**
1. ✅ Verify SSID and password in `config.h` (case-sensitive!)
2. ✅ Ensure using 2.4GHz network (not 5GHz)
3. ✅ Check if network has MAC address filtering
4. ✅ Try moving closer to router
5. ✅ Check Serial Monitor for error messages

**Common Errors:**
```
✗ WiFi connection failed
Check your credentials in config.h
```
→ Double-check SSID and password spelling

### Can't Access Web Interface

**Symptom:** Browser shows "can't reach this page"

**Solutions:**
1. ✅ Confirm device and computer are on same network
2. ✅ Use exact IP address from Serial Monitor
3. ✅ Try `http://` prefix (not `https://`)
4. ✅ Check if firewall is blocking
5. ✅ Ping the IP address to test connectivity

```bash
ping 192.168.1.100
```

### Serial Monitor Shows Gibberish

**Symptom:** Unreadable characters in Serial Monitor

**Solutions:**
1. ✅ Set baud rate to **115200** (not 9600)
2. ✅ Check "Both NL & CR" or "Newline" setting
3. ✅ Try different USB cable
4. ✅ Reset the board

### WiFi Keeps Disconnecting

**Symptom:** Frequent disconnections

**Solutions:**
1. ✅ Check signal strength (RSSI should be > -70 dBm)
2. ✅ Move closer to router or add WiFi extender
3. ✅ Update router firmware
4. ✅ Use external antenna if available
5. ✅ Check for interference from other devices

**Good Signal Levels:**
- `-30 to -50 dBm` - Excellent
- `-50 to -60 dBm` - Good
- `-60 to -70 dBm` - Fair
- `< -70 dBm` - Poor (expect issues)

### Time Not Showing Correctly

**Symptom:** Time shows "Time not set" or wrong timezone

**Solutions:**
1. ✅ Verify internet connection working
2. ✅ Wait 5-10 seconds after WiFi connects
3. ✅ Check timezone offset in config
4. ✅ Try different NTP server

```cpp
#define NTP_SERVER "time.google.com"  // Alternative NTP server
```

## Code Comparison: Basic vs WiFi

| Feature | Basic Version | WiFi Version |
|---------|--------------|--------------|
| File | `petfeeder_nano_esp32.ino` | `petfeeder_wifi.ino` |
| Button Control | ✅ Yes | ✅ Yes |
| Servo Control | ✅ Yes | ✅ Yes |
| WiFi | ❌ No | ✅ Yes |
| Web Interface | ❌ No | ✅ Yes |
| Remote Control | ❌ No | ✅ Yes |
| Statistics | ❌ No | ✅ Yes |
| Time Sync | ❌ No | ✅ Yes |
| REST API | ❌ No | ✅ Yes |

## Advanced Configuration

### Change Web Server Port

Default port is 80. To change:

```cpp
// In petfeeder_wifi.ino, line 49
WebServer server(8080);  // Change to your preferred port
```

Access at: `http://192.168.1.100:8080`

### Adjust WiFi Check Interval

Default checks every 30 seconds. To change:

```cpp
// In petfeeder_wifi.ino, line 43
const unsigned long wifiCheckInterval = 60000;  // 60 seconds
```

### Custom NTP Server

Edit `config.h`:

```cpp
#define NTP_SERVER "time.nist.gov"  // US government time server
```

Other options:
- `time.google.com` - Google's NTP
- `time.cloudflare.com` - Cloudflare's NTP
- `pool.ntp.org` - Pool of global servers (default)

### Enable mDNS (Access by Name)

To access device by name instead of IP (e.g., `petfeeder.local`):

Add to code (after WiFi connection):

```cpp
#include <ESPmDNS.h>

// In setup(), after WiFi connects:
if (MDNS.begin("petfeeder")) {
    Serial.println("mDNS responder started");
    Serial.println("Access at: http://petfeeder.local");
}
```

## Security Considerations

### Current Security Level: LOCAL NETWORK ONLY

⚠️ **Important Security Notes:**

1. **No Authentication**
   - Web interface has no password
   - Anyone on your network can control the feeder
   - Suitable for home networks only

2. **No Encryption**
   - HTTP (not HTTPS)
   - Data transmitted in plain text
   - Credentials in config.h stored in plain text

3. **No Internet Exposure**
   - Device is only accessible on local network
   - Never expose directly to internet
   - No port forwarding recommended

### Recommended Security Practices

For production use, consider adding:
- HTTP Basic Authentication
- HTTPS with TLS certificates
- API key authentication
- Rate limiting on endpoints
- Input validation and sanitization

## Testing Checklist

Before deploying:

- [ ] Basic servo control works
- [ ] All three buttons function correctly
- [ ] WiFi connects successfully
- [ ] Web interface accessible from browser
- [ ] Remote dispense works from web UI
- [ ] API endpoints return correct JSON
- [ ] Auto-reconnection works after WiFi interruption
- [ ] Time displays correctly
- [ ] Statistics increment properly
- [ ] LED indicators work as expected

## Next Steps

Once WiFi is working:

1. **MQTT Integration** - Connect to cloud services
2. **Mobile App** - Build smartphone controller
3. **Scheduling System** - Multiple feeding times
4. **Camera Integration** - Monitor feeding visually
5. **Voice Control** - Alexa/Google Home integration
6. **OTA Updates** - Remote firmware updates

## Support & Resources

- **Serial Monitor** - Your primary debugging tool
- **Web Interface** - http://[YOUR-IP-ADDRESS]
- **API Status** - http://[YOUR-IP-ADDRESS]/status
- **Arduino Forums** - https://forum.arduino.cc
- **ESP32 Documentation** - https://docs.espressif.com

---

**Last Updated:** 2025-11-13
**Version:** 1.0 - WiFi + Web Interface
**Compatible Hardware:** Arduino Nano ESP32
