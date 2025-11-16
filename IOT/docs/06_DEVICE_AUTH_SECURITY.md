# Device Authentication & Security (IOT-008)

## Overview

Version 6 of the PetFeeder firmware implements comprehensive device authentication and security features using **HiveMQ Cloud** as the MQTT broker:

- **TLS/SSL Encryption**: Secure communication using industry-standard TLS
- **Username/Password Authentication**: Secure credential-based authentication
- **CA Certificate Verification**: Validates broker identity
- **Secure Certificate Storage**: Certificates stored in ESP32 flash memory
- **Authentication Logging**: Complete audit trail of all authentication attempts
- **HiveMQ Cloud Integration**: Production-ready cloud MQTT broker

## Security Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     PetFeeder Device                         │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Device ID (MAC-based)                                 │  │
│  │  Unique identifier: PetFeeder-XXXXXX                   │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  Certificate Storage (Flash/NVS)                       │  │
│  │  • Root CA Certificate (ISRG Root X1)                  │  │
│  │  • MQTT Username                                       │  │
│  │  • MQTT Password (encrypted in preferences)            │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  WiFiClientSecure (TLS)                                │  │
│  │  • Server certificate validation                       │  │
│  │  • Encrypted communication (TLS 1.2/1.3)               │  │
│  │  • Username/password authentication                    │  │
│  └───────────────────────────────────────────────────────┘  │
│                           ↓                                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │  MQTT Client (over TLS)                                │  │
│  │  • Secure publish/subscribe                            │  │
│  │  • Command execution                                   │  │
│  │  • Status reporting                                    │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
                           ↓ TLS 1.2/1.3
                           ↓ Port 8883
┌─────────────────────────────────────────────────────────────┐
│              HiveMQ Cloud MQTT Broker                        │
│  • Validates username/password                              │
│  • Provides TLS encryption                                  │
│  • Establishes encrypted channel                            │
│  • Managed cloud service (no server maintenance)            │
└─────────────────────────────────────────────────────────────┘
```

## HiveMQ Cloud vs mTLS

This implementation uses **HiveMQ Cloud** which provides:

✅ **Advantages:**
- **Easier Setup**: No device certificates to manage
- **Cloud-Managed**: HiveMQ handles infrastructure
- **Production-Ready**: Enterprise-grade MQTT broker
- **No Server Maintenance**: Fully managed service
- **Secure**: TLS encryption + username/password auth
- **Free Tier Available**: Great for testing

❌ **When to use mTLS instead:**
- Very high security requirements
- Per-device certificate revocation needed
- Hardware Security Module (HSM) available
- Certificate-based identity critical

## Features Implemented

### 1. Unique Device ID Generation ✅

Each device has a unique identifier generated from its MAC address:

```cpp
// Device ID format: AABBCCDDEEFF (12 hex characters)
uint8_t mac[6];
WiFi.macAddress(mac);
deviceID = String(mac[0], HEX) + String(mac[1], HEX) + ...
deviceName = "PetFeeder-" + deviceID.substring(6);
```

**Benefits:**
- Globally unique identifier
- Persistent across reboots
- No configuration required
- Traceable to hardware

### 2. TLS Server Verification ✅

The device validates the HiveMQ Cloud broker using a CA certificate:

**Certificate Used:**
- **ISRG Root X1**: Let's Encrypt root CA (used by HiveMQ Cloud)
- Valid until 2035
- Publicly trusted certificate

**Implementation:**
```cpp
// Only CA certificate needed for server verification
secureClient.setCACert(rootCA);

// Username/password for authentication (NOT certificates)
mqttClient.connect(
    deviceID.c_str(),
    mqttUser.c_str(),
    mqttPass.c_str(),
    ...
);
```

### 3. Secure Credential Storage ✅

Credentials are stored securely in ESP32 NVS (Non-Volatile Storage):

**Stored Securely:**
- WiFi SSID and password
- MQTT broker address and port
- MQTT username and password
- Device configuration

**Security Features:**
- Encrypted flash storage
- Survives reboots and power loss
- Can be cleared via factory reset
- Not visible in code

```cpp
// Save credentials to NVS
preferences.putString("mqtt_user", mqttUser);
preferences.putString("mqtt_pass", mqttPass);
```

### 4. HiveMQ Cloud Authentication ✅

Secure authentication to HiveMQ Cloud using username/password over TLS:

**Authentication Flow:**
1. Device connects to WiFi
2. Loads CA certificate (ISRG Root X1)
3. Establishes TLS connection to port 8883
4. Validates broker certificate
5. Authenticates with username/password
6. Connection secured with TLS encryption

**Authentication Events Logged:**
```cpp
publishAuthEvent("auth_attempt", "Attempting MQTT connection with TLS");
publishAuthEvent("auth_success", "TLS authentication successful");
publishAuthEvent("auth_failure", "MQTT connection failed");
```

### 5. Certificate Version Tracking ✅

Track certificate metadata for monitoring:

```cpp
struct CertificateInfo {
    const char* issuer;      // "Let's Encrypt (ISRG Root X1)"
    const char* subject;     // "HiveMQ Cloud TLS"
    const char* validFrom;   // "2015-06-04"
    const char* validTo;     // "2035-06-04"
    int version;             // 1
};
```

### 6. Authentication Logging ✅

Complete audit trail of all authentication events:

**Logged Events:**
- WiFi connection attempts
- MQTT connection attempts
- Certificate loading
- BLE configuration sessions
- Factory resets

**Log Structure:**
```cpp
struct AuthLog {
    unsigned long timestamp;
    String result;    // e.g., "MQTT_SUCCESS", "WIFI_FAILED"
    String details;   // Additional context
};
```

**Statistics Tracked:**
- Total authentication attempts
- Successful authentications
- Failed authentications
- Last authentication time

**Logs Available:**
- Serial console (real-time)
- Web interface at `/security`
- MQTT topic `petfeeder/{device_id}/auth`

## Setup Instructions

### Step 1: Create HiveMQ Cloud Account

1. Visit [HiveMQ Cloud Console](https://console.hivemq.cloud/)
2. Create a free account
3. Create a new cluster
4. Note your broker details:
   - **Broker URL**: `xxxxxx.s1.eu.hivemq.cloud`
   - **Port**: `8883` (TLS/SSL)

### Step 2: Create MQTT Credentials

In HiveMQ Cloud Console:

1. Go to **Access Management**
2. Add new credentials:
   - **Username**: e.g., `petfeeder-cindy`
   - **Password**: Strong password (e.g., `Petfeeder1`)
3. Set permissions:
   - **Publish**: `petfeeder/#`
   - **Subscribe**: `petfeeder/#`

### Step 3: Configure Credentials

Edit `IOT/config/config.h`:

```cpp
// HiveMQ Cloud Configuration
#define MQTT_BROKER   "xxxxxx.s1.eu.hivemq.cloud"
#define MQTT_PORT      8883
#define MQTT_USER     "petfeeder-cindy"
#define MQTT_PASSWORD "Petfeeder1"
#define MQTT_SECURE    true  // Always use TLS
```

### Step 4: Certificate Setup

The CA certificate is already included in `IOT/certs/06_certs.h`:

```cpp
// ISRG Root X1 (Let's Encrypt Root CA)
// Used by HiveMQ Cloud - valid until 2035
const char* rootCA = R"EOF(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
...
-----END CERTIFICATE-----
)EOF";
```

**No device certificates needed!** HiveMQ Cloud uses username/password authentication.

### Step 5: Upload Firmware

```bash
# Open 06_petfeeder_secure.ino in Arduino IDE
# Select Board: Arduino Nano ESP32
# Select Port: COM3 (or your port)
# Click Upload
```

### Step 6: Configure via BLE

Use nRF Connect app (Android/iOS):

1. **Connect to device**: `PetFeeder-XXXXXX`
2. **Write WiFi credentials**:
   - SSID → `CHAR_UUID_SSID`
   - Password → `CHAR_UUID_PASSWORD`
3. **Write MQTT broker details**:
   - Broker → `CHAR_UUID_MQTT_BROKER` (e.g., `xxxxxx.s1.eu.hivemq.cloud`)
   - Port → `CHAR_UUID_MQTT_PORT` (write `8883`)
   - User → `CHAR_UUID_MQTT_USER` (e.g., `petfeeder-cindy`)
   - Password → `CHAR_UUID_MQTT_PASS` (e.g., `Petfeeder1`)
4. **Write command**: `CONNECT` → `CHAR_UUID_CONTROL`

### Step 7: Verify Connection

Check connection status:

1. **Serial Monitor**: Look for "✓ MQTT connected with TLS (username/password)"
2. **Web Interface**: Visit `http://{device_ip}/security`
3. **HiveMQ Console**: Check connected clients
4. **MQTT Messages**: Subscribe to `petfeeder/+/status` in HiveMQ

## MQTT Topics

### Published by Device

| Topic | Description | QoS | Example |
|-------|-------------|-----|---------|
| `petfeeder/{device_id}/status` | Device status with security info | 0 | Every 30s |
| `petfeeder/{device_id}/feeding` | Feeding events | 0 | On feeding |
| `petfeeder/{device_id}/alert` | Alert messages | 0 | On events |
| `petfeeder/{device_id}/auth` | Authentication logs | 0 | On auth events |
| `petfeeder/{device_id}/lwt` | Last Will Testament | 1 | On disconnect |

### Subscribed by Device

| Topic | Description | QoS | Commands |
|-------|-------------|-----|----------|
| `petfeeder/{device_id}/command` | Remote commands | 1 | dispense, buzz, status |
| `petfeeder/{device_id}/config` | Configuration updates | 1 | servingTime |

### Example Status Message

```json
{
  "device": "A1B2C3D4E5F6",
  "name": "PetFeeder-D4E5F6",
  "firmware": "6.0.0-hivemq-cloud",
  "status": "online",
  "uptime": 3600,
  "timestamp": "2024-11-16T10:30:00Z",
  "wifi": {
    "rssi": -65,
    "ip": "192.168.1.100"
  },
  "mqtt": {
    "connected": true,
    "secure": true
  },
  "security": {
    "authAttempts": 5,
    "authSuccesses": 5,
    "authFailures": 0
  },
  "feedings": {
    "total": 42,
    "manual": 10,
    "auto": 32
  }
}
```

## Security Best Practices

### Production Deployment

1. **Password Security**:
   - Use strong, unique passwords (16+ characters)
   - Never commit passwords to git
   - Rotate passwords regularly (every 90 days)
   - Use different credentials per device in production

2. **Network Security**:
   - Always use port 8883 (TLS)
   - Never use port 1883 (plaintext)
   - Ensure CA certificate validation enabled
   - Monitor authentication failures

3. **Access Control**:
   - Create separate HiveMQ users per device
   - Use topic-level permissions
   - Monitor authentication logs
   - Disable unused features

4. **Configuration Security**:
   - Never commit `config.h` with real credentials
   - Use environment variables in CI/CD
   - Encrypt credentials in BLE transfers
   - Clear NVS on device decommissioning

### Development/Testing

1. **Test Credentials**:
   - Use separate test cluster
   - Different username/password for testing
   - OK to use weaker passwords in development
   - Always use TLS even in testing

2. **Monitoring**:
   - Check HiveMQ Cloud dashboard regularly
   - Monitor authentication failure rates
   - Set up alerts for anomalies
   - Review connection logs

## Troubleshooting

### Issue: "✗ MQTT failed, rc=-2"

**Cause:** Network connection issue

**Solutions:**
```cpp
// Check WiFi connection
if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
}

// Verify broker URL in config.h
Serial.println(MQTT_BROKER);  // Should be: xxxxxx.s1.eu.hivemq.cloud
```

### Issue: "✗ MQTT failed, rc=4"

**Cause:** Bad username/password

**Solutions:**
1. Verify credentials in HiveMQ Cloud Console
2. Check `config.h` credentials match HiveMQ
3. Ensure no extra spaces in credentials
4. Try creating new credentials

### Issue: "✗ MQTT failed, rc=5"

**Cause:** Not authorized (permissions issue)

**Solutions:**
1. Check HiveMQ Access Management
2. Ensure user has publish/subscribe permissions
3. Verify topic patterns: `petfeeder/#`
4. Check if account is active

### Issue: "Certificate validation failed"

**Cause:** CA certificate issue or time not synchronized

**Solutions:**
```cpp
// Check NTP sync
configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
delay(2000);  // Wait for sync

// Verify certificate loaded
if (certificatesLoaded) {
    Serial.println("✓ Certificates loaded");
} else {
    Serial.println("✗ No certificates");
}
```

### Issue: Connection works then drops

**Cause:** Keep-alive timeout

**Solutions:**
```cpp
// Increase keep-alive interval
mqttClient.setKeepAlive(60);  // 60 seconds

// Ensure loop() calls mqttClient.loop() regularly
void loop() {
    mqttClient.loop();  // Process MQTT
    delay(10);
}
```

## Web Interface

### Main Dashboard (`/`)

Displays:
- Device information
- Security status (TLS enabled)
- Certificate information
- Authentication statistics
- Feeding controls

### Security Dashboard (`/security`)

Detailed security view:
- Authentication statistics
- Recent authentication logs
- Certificate version and issuer
- Success/failure rates
- Certificate validity period

Example:

```
🔒 Security Status

Certificates Loaded: Yes
MQTT Port: 8883 (Secure)
Connection Status: Connected
Certificate Version: 1
Issuer: Let's Encrypt (ISRG Root X1)
Subject: HiveMQ Cloud TLS
Valid From: 2015-06-04
Valid To: 2035-06-04
Auth Attempts: 10
Auth Successes: 10
Auth Failures: 0
Last Auth Attempt: 45s ago
```

### API Endpoints

```bash
# Get status (JSON)
curl http://{device_ip}/status

# Trigger feeding
curl http://{device_ip}/dispense

# Update config
curl http://{device_ip}/config?servingTime=1500

# View security info
curl http://{device_ip}/security
```

## Performance Considerations

### TLS Overhead

- **Connection time**: +2-3 seconds for TLS handshake
- **CPU usage**: ~15% during handshake, <5% steady state
- **Memory**: ~40KB for TLS buffers
- **Battery impact**: Minimal on AC-powered device

### Optimizations

```cpp
// Increase MQTT buffer for TLS
mqttClient.setBufferSize(512);  // Default: 256

// Reduce status publish frequency if needed
const unsigned long statusPublishInterval = 60000;  // 1 minute

// Enable WiFi power save (if battery powered)
WiFi.setSleep(WIFI_PS_MIN_MODEM);  // Light sleep mode
```

## HiveMQ Cloud Features

### Free Tier Includes:
- ✅ Up to 100 concurrent connections
- ✅ 10 GB data transfer/month
- ✅ TLS/SSL encryption
- ✅ Retained messages
- ✅ Last Will and Testament
- ✅ Basic monitoring dashboard

### Paid Tiers Add:
- Higher connection limits
- More data transfer
- Multiple clusters
- Advanced monitoring
- Custom integrations
- SLA guarantees

## Testing Checklist

- [ ] Create HiveMQ Cloud account and cluster
- [ ] Generate MQTT username/password
- [ ] Update config.h with credentials
- [ ] Upload firmware to device
- [ ] Configure via BLE (or use config.h defaults)
- [ ] Verify TLS connection (check Serial Monitor)
- [ ] Subscribe to topics in HiveMQ console
- [ ] Test dispense command via MQTT
- [ ] Check authentication logs in `/security`
- [ ] Monitor connection stability (24+ hours)
- [ ] Test network reconnection
- [ ] Verify certificate expiry tracking

## Migration from mTLS

If migrating from certificate-based (mTLS) authentication:

1. **Remove device certificates**:
   - Delete `deviceCert` and `deviceKey` references
   - Keep only `rootCA` certificate

2. **Add username/password**:
   - Create HiveMQ Cloud credentials
   - Update `config.h` with username/password

3. **Update connection code**:
   ```cpp
   // Old (mTLS)
   secureClient.setCertificate(deviceCert);
   secureClient.setPrivateKey(deviceKey);

   // New (Username/Password)
   // Just use CA certificate + credentials in connect()
   ```

4. **Test thoroughly**:
   - Verify authentication works
   - Check all MQTT features still work
   - Monitor for connection issues

## Compliance

This implementation supports:

- **IoT Security Foundation**: Device identity, secure communication
- **OWASP IoT Top 10**: Addresses weak authentication, insecure communication
- **NIST Cybersecurity Framework**: Identify, protect, detect
- **GDPR**: Secure data transmission with TLS encryption

## Resources

- [HiveMQ Cloud Documentation](https://docs.hivemq.com/hivemq-cloud/)
- [HiveMQ Cloud Console](https://console.hivemq.cloud/)
- [ESP32 WiFiClientSecure](https://github.com/espressif/arduino-esp32/tree/master/libraries/WiFiClientSecure)
- [MQTT Security Best Practices](https://www.hivemq.com/mqtt-security-fundamentals/)
- [Let's Encrypt Root Certificates](https://letsencrypt.org/certificates/)

## Support

For issues or questions:
- Check serial output for error messages
- Visit `/security` page for authentication logs
- Review HiveMQ Cloud client logs
- Test with MQTT Explorer or mosquitto_sub
- Open GitHub issue with logs attached

---

**Document Version**: 2.0
**Last Updated**: 2024-11-16
**Firmware Version**: 6.0.0-hivemq-cloud
**Task**: IOT-008
**MQTT Broker**: HiveMQ Cloud
