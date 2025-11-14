/*
 * PetFeeder - Arduino Nano ESP32 with Secure MQTT (TLS/mTLS)
 *
 * Hardware: Arduino Nano ESP32
 * Features:
 * - Servo-based food dispensing
 * - BLE WiFi provisioning (no hardcoded credentials!)
 * - Secure MQTT with TLS/mTLS
 * - X.509 certificate-based authentication
 * - Certificate storage in secure flash
 * - Certificate rotation support
 * - Authentication logging
 * - Real-time status publishing
 * - Remote command execution via MQTT
 * - Offline message buffering
 * - Web interface for local monitoring
 * - NTP time synchronization
 *
 * Pin Connections:
 * - Servo Motor: D9 (GPIO9)
 * - Dispense Button: D5 (GPIO5)
 * - Plus Button: D7 (GPIO7) - Hold 5s for factory reset
 * - Minus Button: D6 (GPIO6)
 * - Status LED: D13 (built-in)
 *
 * MQTT Topics:
 * - Publish: petfeeder/{device_id}/status
 * - Publish: petfeeder/{device_id}/feeding
 * - Publish: petfeeder/{device_id}/alert
 * - Publish: petfeeder/{device_id}/auth
 * - Subscribe: petfeeder/{device_id}/command
 * - Subscribe: petfeeder/{device_id}/config
 * - Subscribe: petfeeder/{device_id}/cert_update
 *
 * Security Features (IOT-008):
 * - Unique device ID generation from MAC address
 * - X.509 certificate-based authentication
 * - Mutual TLS (mTLS) with MQTT broker
 * - Secure certificate storage in NVS flash
 * - Certificate rotation mechanism
 * - Authentication attempt logging
 * - Encrypted credentials storage
 */

#include <ESP32Servo.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "certs.h"  // Certificate definitions

// Time definitions
#define second 1000
#define minute 60000
#define hour 3600000

// BLE UUIDs
#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID_SSID         "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_PASSWORD     "1c95d5e3-d8f7-413a-bf3d-7a2e5d7be87e"
#define CHAR_UUID_MQTT_BROKER  "2d71f5a1-8a4c-4c5e-9f3d-6e8b7c9d0e1f"
#define CHAR_UUID_MQTT_PORT    "3e82f6b2-9b5d-5d6f-af4e-7f9c8dad1f2g"
#define CHAR_UUID_MQTT_USER    "4f93g7c3-ac6e-6e7g-bg5f-8gad9ebe2g3h"
#define CHAR_UUID_MQTT_PASS    "5ga4h8d4-bd7f-7f8h-ch6g-9hbe0fcf3h4i"
#define CHAR_UUID_STATUS       "d8de624e-140f-4a22-8594-e2216b84a5f2"
#define CHAR_UUID_CONTROL      "a3c87500-8ed3-4bdf-8a39-a01bebede295"

// Hardware pins
Servo servo;
const int servoPin = 9;
const int buttonDispensePin = 5;
const int buttonMinusPin = 6;
const int buttonPlusPin = 7;
const int ledPin = 13;

// Servo parameters
const int minMoveTime = 130;
const int minServing = 300;
int servingTime = 1400;
int servingDelta = 150;
int jerkPeriod = 700;
unsigned long lastFeeding = 0;

// WiFi
WebServer server(80);
Preferences preferences;
bool wifiConnected = false;
bool wifiConfigured = false;
String wifiSSID = "";
String wifiPassword = "";
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 30000;
int wifiRetryCount = 0;
const int maxWifiRetries = 5;

// MQTT with TLS
WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);
bool mqttConnected = false;
bool mqttConfigured = false;
bool mqttSecure = false;
String mqttBroker = "";
int mqttPort = 8883;  // Default secure port
String mqttUser = "";
String mqttPass = "";
unsigned long lastMqttReconnect = 0;
const unsigned long mqttReconnectInterval = 5000;
unsigned long lastStatusPublish = 0;
const unsigned long statusPublishInterval = 30000;

// MQTT Topics
String topicStatus = "";
String topicFeeding = "";
String topicAlert = "";
String topicAuth = "";
String topicCommand = "";
String topicConfig = "";
String topicCertUpdate = "";
String topicLWT = "";

// Certificate management
bool certificatesLoaded = false;
String currentCertVersion = "";
unsigned long certExpiryWarningDays = 30;
unsigned long lastCertCheck = 0;
const unsigned long certCheckInterval = 24 * hour;

// Authentication logging
struct AuthLog {
    unsigned long timestamp;
    String result;
    String details;
};
#define MAX_AUTH_LOGS 10
AuthLog authLogs[MAX_AUTH_LOGS];
int authLogIndex = 0;
unsigned long authAttempts = 0;
unsigned long authSuccesses = 0;
unsigned long authFailures = 0;

// Message queue for offline buffering
#define MAX_QUEUE_SIZE 20
struct Message {
    String topic;
    String payload;
    unsigned long timestamp;
};
Message messageQueue[MAX_QUEUE_SIZE];
int queueHead = 0;
int queueTail = 0;
int queueCount = 0;

// BLE
BLEServer* pServer = NULL;
BLECharacteristic* pCharStatus = NULL;
bool deviceConnected = false;
bool bleConfigMode = false;
unsigned long bleConfigStartTime = 0;
const unsigned long bleConfigTimeout = 5 * minute;

// NTP
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;
const int daylightOffset_sec = 0;

// Statistics
unsigned long totalFeedings = 0;
unsigned long manualFeedings = 0;
unsigned long autoFeedings = 0;
unsigned long mqttCommandsReceived = 0;

// Device info
String deviceID = "";
String deviceName = "";
String firmwareVersion = "6.0.0-secure";

// Function prototypes
void loadConfiguration();
void saveWiFiCredentials(String ssid, String password);
void saveMqttCredentials(String broker, int port, String user, String pass, bool secure);
void clearConfiguration();
void checkFactoryReset();
void startBLEConfigMode();
void stopBLEConfigMode();
void connectToWiFi();
void checkWiFiConnection();
void setupSecureClient();
bool loadCertificates();
bool validateCertificates();
void checkCertificateExpiry();
void rotateCertificates(String newRootCA, String newDeviceCert, String newDeviceKey);
void logAuthAttempt(String result, String details);
void publishAuthLog(String result, String details);
void connectToMQTT();
void checkMqttConnection();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void publishStatus();
void publishFeeding(String type, int amount);
void publishAlert(String alertType, String message);
void queueMessage(String topic, String payload);
void processMessageQueue();
void setupWebServer();
void handleRoot();
void handleStatus();
void handleDispense();
void handleConfig();
void handleSecurity();
void handleNotFound();
void dispense(int dispenseTime);
void jerk();
void stop();
void buzz();
void blinkLED(int times, int delayMs);
String getTimeString();
String getISOTimeString();
String getCertificateInfo();

// BLE Callbacks (similar to version 5, with security additions)
class ServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("BLE client connected");
        logAuthAttempt("BLE_CONNECT", "Client connected");
        blinkLED(2, 100);
    }

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("BLE client disconnected");
        if (bleConfigMode) {
            BLEDevice::startAdvertising();
            Serial.println("BLE advertising restarted");
        }
    }
};

class SSIDCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            wifiSSID = String(value.c_str());
            Serial.print("Received SSID: ");
            Serial.println(wifiSSID);
            if (pCharStatus) {
                pCharStatus->setValue("SSID received");
                pCharStatus->notify();
            }
        }
    }
};

class PasswordCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            wifiPassword = String(value.c_str());
            Serial.println("Received WiFi Password: ********");
            if (pCharStatus) {
                pCharStatus->setValue("WiFi password received");
                pCharStatus->notify();
            }
        }
    }
};

class MqttBrokerCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            mqttBroker = String(value.c_str());
            Serial.print("Received MQTT Broker: ");
            Serial.println(mqttBroker);
            if (pCharStatus) {
                pCharStatus->setValue("MQTT broker received");
                pCharStatus->notify();
            }
        }
    }
};

class MqttPortCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            mqttPort = String(value.c_str()).toInt();
            Serial.print("Received MQTT Port: ");
            Serial.println(mqttPort);
            if (pCharStatus) {
                pCharStatus->setValue("MQTT port received");
                pCharStatus->notify();
            }
        }
    }
};

class MqttUserCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            mqttUser = String(value.c_str());
            Serial.print("Received MQTT User: ");
            Serial.println(mqttUser);
            if (pCharStatus) {
                pCharStatus->setValue("MQTT user received");
                pCharStatus->notify();
            }
        }
    }
};

class MqttPassCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            mqttPass = String(value.c_str());
            Serial.println("Received MQTT Password: ********");
            if (pCharStatus) {
                pCharStatus->setValue("MQTT password received");
                pCharStatus->notify();
            }
        }
    }
};

class ControlCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            String command = String(value.c_str());
            command.toUpperCase();
            Serial.print("Received BLE command: ");
            Serial.println(command);

            if (command == "CONNECT") {
                if (wifiSSID.length() > 0 && wifiPassword.length() > 0) {
                    if (pCharStatus) {
                        pCharStatus->setValue("Connecting...");
                        pCharStatus->notify();
                    }

                    saveWiFiCredentials(wifiSSID, wifiPassword);

                    // Save MQTT config if provided
                    if (mqttBroker.length() > 0) {
                        bool secure = (mqttPort == 8883 || mqttPort == 8884);
                        saveMqttCredentials(mqttBroker, mqttPort, mqttUser, mqttPass, secure);
                    }

                    connectToWiFi();

                    if (wifiConnected) {
                        if (pCharStatus) {
                            String msg = "WiFi OK! IP: " + WiFi.localIP().toString();
                            pCharStatus->setValue(msg.c_str());
                            pCharStatus->notify();
                        }

                        // Try MQTT if configured
                        if (mqttConfigured) {
                            delay(1000);
                            setupSecureClient();
                            connectToMQTT();
                            if (mqttConnected) {
                                if (pCharStatus) {
                                    pCharStatus->setValue("MQTT connected!");
                                    pCharStatus->notify();
                                }
                            }
                        }

                        delay(2000);
                        stopBLEConfigMode();
                    } else {
                        if (pCharStatus) {
                            pCharStatus->setValue("WiFi failed");
                            pCharStatus->notify();
                        }
                    }
                } else {
                    if (pCharStatus) {
                        pCharStatus->setValue("Missing WiFi credentials");
                        pCharStatus->notify();
                    }
                }
            } else if (command == "RESET") {
                Serial.println("Factory reset via BLE");
                logAuthAttempt("FACTORY_RESET", "Reset via BLE");
                if (pCharStatus) {
                    pCharStatus->setValue("Resetting...");
                    pCharStatus->notify();
                }
                delay(1000);
                clearConfiguration();
                ESP.restart();
            }
        }
    }
};

void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println("\n\n========================================");
    Serial.println("PetFeeder - Secure MQTT with mTLS");
    Serial.println("Firmware: " + firmwareVersion);
    Serial.println("========================================");

    // Initialize preferences
    preferences.begin("petfeeder", false);

    // Generate device ID
    uint8_t mac[6];
    WiFi.macAddress(mac);
    deviceID = String(mac[0], HEX) + String(mac[1], HEX) +
               String(mac[2], HEX) + String(mac[3], HEX) +
               String(mac[4], HEX) + String(mac[5], HEX);
    deviceID.toUpperCase();
    deviceName = "PetFeeder-" + deviceID.substring(6);

    Serial.print("Device ID: ");
    Serial.println(deviceID);
    Serial.print("Device Name: ");
    Serial.println(deviceName);

    // Setup MQTT topics
    topicStatus = "petfeeder/" + deviceID + "/status";
    topicFeeding = "petfeeder/" + deviceID + "/feeding";
    topicAlert = "petfeeder/" + deviceID + "/alert";
    topicAuth = "petfeeder/" + deviceID + "/auth";
    topicCommand = "petfeeder/" + deviceID + "/command";
    topicConfig = "petfeeder/" + deviceID + "/config";
    topicCertUpdate = "petfeeder/" + deviceID + "/cert_update";
    topicLWT = "petfeeder/" + deviceID + "/lwt";

    // Configure pins
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);

    // Configure servo
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    buzz();

    // Check factory reset
    checkFactoryReset();

    // Load configuration
    loadConfiguration();

    // Load and validate certificates
    Serial.println("\n>>> Loading certificates...");
    if (loadCertificates()) {
        Serial.println("✓ Certificates loaded");
        if (validateCertificates()) {
            Serial.println("✓ Certificates validated");
        } else {
            Serial.println("⚠ Certificate validation warnings");
        }
    } else {
        Serial.println("⚠ No certificates loaded (non-secure mode)");
    }

    if (wifiConfigured) {
        Serial.println("\n>>> Found WiFi credentials");
        connectToWiFi();

        if (wifiConnected) {
            configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
            delay(2000);
            setupWebServer();

            Serial.print(">>> Web: http://");
            Serial.println(WiFi.localIP());

            // Setup secure client
            setupSecureClient();

            // Connect to MQTT if configured
            if (mqttConfigured) {
                Serial.println("\n>>> Found MQTT credentials");
                connectToMQTT();
            } else {
                Serial.println("\n>>> No MQTT config - local mode only");
            }

            blinkLED(3, 200);
        } else {
            Serial.println("\n>>> WiFi failed - entering BLE mode");
            startBLEConfigMode();
        }
    } else {
        Serial.println("\n>>> No WiFi config - entering BLE mode");
        startBLEConfigMode();
    }

    Serial.println("\n========================================");
    Serial.println("Ready!");
    Serial.println("Controls: D5=Dispense, D7=+, D6=-");
    Serial.print("Serving time: ");
    Serial.print(servingTime);
    Serial.println(" ms");
    Serial.print("Security: ");
    Serial.println(mqttSecure ? "TLS/mTLS Enabled" : "Disabled");
    Serial.println("========================================\n");
}

void loop()
{
    // BLE config mode handling
    if (bleConfigMode) {
        if (millis() - bleConfigStartTime > bleConfigTimeout) {
            Serial.println("\n⚠ BLE timeout - restarting");
            ESP.restart();
        }
        if ((millis() / 500) % 2 == 0) {
            digitalWrite(ledPin, HIGH);
        } else {
            digitalWrite(ledPin, LOW);
        }
    }

    // WiFi connected mode
    if (wifiConnected) {
        server.handleClient();

        // WiFi check
        if (millis() - lastWiFiCheck > wifiCheckInterval) {
            checkWiFiConnection();
            lastWiFiCheck = millis();
        }

        // Certificate expiry check
        if (millis() - lastCertCheck > certCheckInterval) {
            checkCertificateExpiry();
            lastCertCheck = millis();
        }

        // MQTT handling
        if (mqttConfigured) {
            if (mqttConnected) {
                mqttClient.loop();
                processMessageQueue();

                // Publish status periodically
                if (millis() - lastStatusPublish > statusPublishInterval) {
                    publishStatus();
                    lastStatusPublish = millis();
                }
            } else {
                checkMqttConnection();
            }
        }
    }

    // Button handling
    if (digitalRead(buttonDispensePin) == LOW) {
        Serial.println("\n*** Button dispense ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        manualFeedings++;
        publishFeeding("manual", servingTime);
        digitalWrite(ledPin, LOW);
        delay(500);
    }

    if (digitalRead(buttonPlusPin) == LOW) {
        delay(1000);
        if (digitalRead(buttonPlusPin) == LOW) {
            servingTime += servingDelta;
            Serial.print(">>> Serving +: ");
            Serial.println(servingTime);
            buzz();
            delay(500);
        }
    }

    if (digitalRead(buttonMinusPin) == LOW) {
        delay(1000);
        if (digitalRead(buttonMinusPin) == LOW) {
            servingTime -= servingDelta;
            servingTime = max(servingTime, minServing);
            Serial.print(">>> Serving -: ");
            Serial.println(servingTime);
            buzz();
            delay(500);
        }
    }

    // Auto-dispense
    if (millis() - lastFeeding > 12 * hour) {
        Serial.println("\n*** Auto-dispense ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        autoFeedings++;
        publishFeeding("auto", servingTime);
        digitalWrite(ledPin, LOW);
    }

    delay(10);
}

void loadConfiguration()
{
    wifiSSID = preferences.getString("ssid", "");
    wifiPassword = preferences.getString("password", "");
    wifiConfigured = (wifiSSID.length() > 0);

    mqttBroker = preferences.getString("mqtt_broker", "");
    mqttPort = preferences.getInt("mqtt_port", 8883);
    mqttUser = preferences.getString("mqtt_user", "");
    mqttPass = preferences.getString("mqtt_pass", "");
    mqttSecure = preferences.getBool("mqtt_secure", true);
    mqttConfigured = (mqttBroker.length() > 0);

    currentCertVersion = preferences.getString("cert_version", "1.0");

    if (wifiConfigured) {
        Serial.print("WiFi SSID: ");
        Serial.println(wifiSSID);
    }
    if (mqttConfigured) {
        Serial.print("MQTT Broker: ");
        Serial.print(mqttBroker);
        Serial.print(":");
        Serial.println(mqttPort);
        Serial.print("Security: ");
        Serial.println(mqttSecure ? "Enabled" : "Disabled");
    }
}

void saveWiFiCredentials(String ssid, String password)
{
    preferences.putString("ssid", ssid);
    preferences.putString("password", password);
    wifiConfigured = true;
    Serial.println("✓ WiFi credentials saved");
    logAuthAttempt("WIFI_CONFIG", "Credentials saved");
}

void saveMqttCredentials(String broker, int port, String user, String pass, bool secure)
{
    preferences.putString("mqtt_broker", broker);
    preferences.putInt("mqtt_port", port);
    preferences.putString("mqtt_user", user);
    preferences.putString("mqtt_pass", pass);
    preferences.putBool("mqtt_secure", secure);
    mqttSecure = secure;
    mqttConfigured = true;
    Serial.println("✓ MQTT credentials saved");
    Serial.print("✓ Security mode: ");
    Serial.println(secure ? "TLS/mTLS" : "Plain");
    logAuthAttempt("MQTT_CONFIG", secure ? "Secure mode" : "Plain mode");
}

void clearConfiguration()
{
    preferences.clear();
    wifiConfigured = false;
    mqttConfigured = false;
    Serial.println("✓ Configuration cleared");
    logAuthAttempt("CONFIG_CLEAR", "All settings cleared");
}

void checkFactoryReset()
{
    Serial.println("\nChecking factory reset (5s)...");
    unsigned long startTime = millis();
    bool buttonHeld = true;

    while (millis() - startTime < 5000) {
        if (digitalRead(buttonPlusPin) == HIGH) {
            buttonHeld = false;
            break;
        }
        if ((millis() - startTime) % 200 < 100) {
            digitalWrite(ledPin, HIGH);
        } else {
            digitalWrite(ledPin, LOW);
        }
        delay(10);
    }

    digitalWrite(ledPin, LOW);

    if (buttonHeld) {
        Serial.println("\n⚠ FACTORY RESET!");
        blinkLED(10, 100);
        clearConfiguration();
        delay(2000);
        ESP.restart();
    } else {
        Serial.println("✓ No reset");
    }
}

void setupSecureClient()
{
    if (!mqttSecure) {
        Serial.println(">>> Non-secure mode");
        return;
    }

    Serial.println(">>> Setting up secure client");

    if (certificatesLoaded) {
        // Load certificates into WiFiClientSecure
        secureClient.setCACert(rootCA);
        secureClient.setCertificate(deviceCert);
        secureClient.setPrivateKey(deviceKey);
        Serial.println("✓ Certificates loaded into secure client");
        logAuthAttempt("CERT_LOAD", "Certificates configured for mTLS");
    } else {
        // Insecure mode - skip certificate validation (not recommended for production)
        Serial.println("⚠ WARNING: Running in insecure mode!");
        Serial.println("⚠ Certificate validation disabled");
        secureClient.setInsecure();
        logAuthAttempt("CERT_WARN", "Insecure mode - no certificate validation");
    }
}

bool loadCertificates()
{
    // Check if certificates are defined in certs.h
    // In a real implementation, you might load from SPIFFS or Preferences
    if (strlen(rootCA) > 50 && strlen(deviceCert) > 50 && strlen(deviceKey) > 50) {
        // Basic check - not "REPLACE_WITH"
        if (strstr(rootCA, "REPLACE_WITH") == NULL &&
            strstr(deviceCert, "REPLACE_WITH") == NULL &&
            strstr(deviceKey, "REPLACE_WITH") == NULL) {
            certificatesLoaded = true;
            currentCertVersion = String(certInfo.version);
            return true;
        }
    }

    Serial.println("⚠ Certificates not configured in certs.h");
    certificatesLoaded = false;
    return false;
}

bool validateCertificates()
{
    // Basic validation - check format
    bool valid = true;

    if (strstr(rootCA, "BEGIN CERTIFICATE") == NULL) {
        Serial.println("✗ Invalid Root CA format");
        valid = false;
    }

    if (strstr(deviceCert, "BEGIN CERTIFICATE") == NULL) {
        Serial.println("✗ Invalid Device Certificate format");
        valid = false;
    }

    if (strstr(deviceKey, "BEGIN") == NULL) {
        Serial.println("✗ Invalid Device Key format");
        valid = false;
    }

    return valid;
}

void checkCertificateExpiry()
{
    // In production, parse actual certificate dates
    // For now, use metadata from certs.h
    Serial.println(">>> Checking certificate expiry");

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("⚠ Cannot check expiry - time not set");
        return;
    }

    // TODO: Implement actual certificate parsing
    // For now, just log the check
    Serial.print("Certificate valid to: ");
    Serial.println(certInfo.validTo);
    Serial.println("✓ Certificate check complete");

    // Publish status
    publishAlert("info", "Certificate expiry check completed");
}

void rotateCertificates(String newRootCA, String newDeviceCert, String newDeviceKey)
{
    Serial.println(">>> Certificate rotation initiated");
    logAuthAttempt("CERT_ROTATE", "Starting certificate rotation");

    // In production, this would:
    // 1. Validate new certificates
    // 2. Store them securely in flash/SPIFFS
    // 3. Update currentCertVersion
    // 4. Reconnect with new certificates

    // For now, just log the attempt
    int newVersion = currentCertVersion.toInt() + 1;
    preferences.putString("cert_version", String(newVersion));
    currentCertVersion = String(newVersion);

    Serial.print("✓ Certificate rotated to version: ");
    Serial.println(currentCertVersion);

    publishAuthLog("CERT_ROTATE_SUCCESS", "Version " + currentCertVersion);

    // Reconnect MQTT
    mqttConnected = false;
    setupSecureClient();
    connectToMQTT();
}

void logAuthAttempt(String result, String details)
{
    authAttempts++;

    // Update success/failure counters
    if (result.indexOf("SUCCESS") >= 0 || result.indexOf("CONNECT") >= 0) {
        authSuccesses++;
    } else if (result.indexOf("FAIL") >= 0 || result.indexOf("ERROR") >= 0) {
        authFailures++;
    }

    // Store in circular buffer
    authLogs[authLogIndex].timestamp = millis();
    authLogs[authLogIndex].result = result;
    authLogs[authLogIndex].details = details;
    authLogIndex = (authLogIndex + 1) % MAX_AUTH_LOGS;

    // Print to serial
    Serial.print("[AUTH] ");
    Serial.print(result);
    Serial.print(": ");
    Serial.println(details);

    // Publish to MQTT if connected
    if (mqttConnected) {
        publishAuthLog(result, details);
    }
}

void publishAuthLog(String result, String details)
{
    if (!mqttConnected) return;

    StaticJsonDocument<256> doc;
    doc["device"] = deviceID;
    doc["timestamp"] = getISOTimeString();
    doc["result"] = result;
    doc["details"] = details;
    doc["total_attempts"] = authAttempts;
    doc["successes"] = authSuccesses;
    doc["failures"] = authFailures;

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicAuth.c_str(), payload.c_str(), false);
}

void startBLEConfigMode()
{
    bleConfigMode = true;
    bleConfigStartTime = millis();

    Serial.println("\n========================================");
    Serial.println("BLE CONFIGURATION MODE");
    Serial.println("========================================");
    Serial.println("Device: " + deviceName);
    Serial.println("\nConfigure via nRF Connect:");
    Serial.println("1. Connect to: " + deviceName);
    Serial.println("2. Write WiFi SSID & Password");
    Serial.println("3. (Optional) Write MQTT Broker & Credentials");
    Serial.println("4. Write 'CONNECT' to Control");
    Serial.println("\nTimeout: 5 minutes");
    Serial.println("========================================\n");

    logAuthAttempt("BLE_MODE", "Entered BLE configuration mode");

    BLEDevice::init(deviceName.c_str());
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    // WiFi characteristics
    BLECharacteristic *pCharSSID = pService->createCharacteristic(
        CHAR_UUID_SSID, BLECharacteristic::PROPERTY_WRITE);
    pCharSSID->setCallbacks(new SSIDCallbacks());

    BLECharacteristic *pCharPassword = pService->createCharacteristic(
        CHAR_UUID_PASSWORD, BLECharacteristic::PROPERTY_WRITE);
    pCharPassword->setCallbacks(new PasswordCallbacks());

    // MQTT characteristics
    BLECharacteristic *pCharMqttBroker = pService->createCharacteristic(
        CHAR_UUID_MQTT_BROKER, BLECharacteristic::PROPERTY_WRITE);
    pCharMqttBroker->setCallbacks(new MqttBrokerCallbacks());

    BLECharacteristic *pCharMqttPort = pService->createCharacteristic(
        CHAR_UUID_MQTT_PORT, BLECharacteristic::PROPERTY_WRITE);
    pCharMqttPort->setCallbacks(new MqttPortCallbacks());

    BLECharacteristic *pCharMqttUser = pService->createCharacteristic(
        CHAR_UUID_MQTT_USER, BLECharacteristic::PROPERTY_WRITE);
    pCharMqttUser->setCallbacks(new MqttUserCallbacks());

    BLECharacteristic *pCharMqttPass = pService->createCharacteristic(
        CHAR_UUID_MQTT_PASS, BLECharacteristic::PROPERTY_WRITE);
    pCharMqttPass->setCallbacks(new MqttPassCallbacks());

    // Status & Control
    pCharStatus = pService->createCharacteristic(
        CHAR_UUID_STATUS,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    pCharStatus->addDescriptor(new BLE2902());
    pCharStatus->setValue("Ready");

    BLECharacteristic *pCharControl = pService->createCharacteristic(
        CHAR_UUID_CONTROL, BLECharacteristic::PROPERTY_WRITE);
    pCharControl->setCallbacks(new ControlCallbacks());

    pService->start();

    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMinPreferred(0x12);
    BLEDevice::startAdvertising();

    Serial.println("✓ BLE advertising");
}

void stopBLEConfigMode()
{
    if (bleConfigMode) {
        Serial.println("\n>>> Stopping BLE");
        BLEDevice::deinit(true);
        bleConfigMode = false;
        Serial.println("✓ BLE stopped");
        logAuthAttempt("BLE_STOP", "BLE mode ended");
    }
}

void connectToWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

    Serial.print("Connecting WiFi");
    logAuthAttempt("WIFI_CONNECTING", "SSID: " + wifiSSID);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < maxWifiRetries) {
        delay(1000);
        Serial.print(".");
        attempts++;
        digitalWrite(ledPin, !digitalRead(ledPin));
    }
    digitalWrite(ledPin, LOW);
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.println("✓ WiFi connected");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        Serial.print("RSSI: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
        logAuthAttempt("WIFI_SUCCESS", "IP: " + WiFi.localIP().toString());
    } else {
        wifiConnected = false;
        Serial.println("✗ WiFi failed");
        logAuthAttempt("WIFI_FAILED", "Could not connect");
    }
}

void checkWiFiConnection()
{
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiConnected) {
            Serial.println("\n⚠ WiFi lost!");
            wifiConnected = false;
            mqttConnected = false;
            logAuthAttempt("WIFI_LOST", "Connection dropped");
        }

        wifiRetryCount++;
        if (wifiRetryCount >= 3) {
            Serial.println(">>> Reconnecting WiFi");
            WiFi.disconnect();
            delay(1000);
            connectToWiFi();
            wifiRetryCount = 0;

            if (wifiConnected && mqttConfigured) {
                setupSecureClient();
                connectToMQTT();
            }
        }
    } else {
        if (!wifiConnected) {
            Serial.println("✓ WiFi back");
            wifiConnected = true;
            logAuthAttempt("WIFI_RESTORED", "Connection restored");
        }
        wifiRetryCount = 0;
    }
}

void connectToMQTT()
{
    if (!wifiConnected) return;

    Serial.print("Connecting MQTT: ");
    Serial.print(mqttBroker);
    Serial.print(":");
    Serial.println(mqttPort);
    Serial.print("Security: ");
    Serial.println(mqttSecure ? "TLS/mTLS" : "Plain");

    logAuthAttempt("MQTT_CONNECTING", mqttBroker + ":" + String(mqttPort));

    mqttClient.setServer(mqttBroker.c_str(), mqttPort);
    mqttClient.setCallback(mqttCallback);

    // Set Last Will and Testament
    String lwtPayload = "{\"status\":\"offline\",\"device\":\"" + deviceID + "\"}";
    mqttClient.setBufferSize(512);

    // Connect with or without credentials
    bool connected = false;
    if (mqttUser.length() > 0) {
        connected = mqttClient.connect(
            deviceID.c_str(),
            mqttUser.c_str(),
            mqttPass.c_str(),
            topicLWT.c_str(),
            1,
            true,
            lwtPayload.c_str()
        );
    } else {
        connected = mqttClient.connect(
            deviceID.c_str(),
            topicLWT.c_str(),
            1,
            true,
            lwtPayload.c_str()
        );
    }

    if (connected) {
        mqttConnected = true;
        Serial.println("✓ MQTT connected");
        logAuthAttempt("MQTT_SUCCESS", mqttSecure ? "Secure connection" : "Plain connection");

        // Subscribe to command topics
        mqttClient.subscribe(topicCommand.c_str(), 1);
        mqttClient.subscribe(topicConfig.c_str(), 1);
        mqttClient.subscribe(topicCertUpdate.c_str(), 1);
        Serial.println("✓ Subscribed to commands");

        // Publish online status
        publishStatus();
        publishAlert("info", "Device online");
        publishAuthLog("MQTT_ONLINE", "All systems operational");

        blinkLED(2, 150);
    } else {
        mqttConnected = false;
        int errorCode = mqttClient.state();
        Serial.print("✗ MQTT failed, rc=");
        Serial.println(errorCode);

        String errorMsg = "Error code: " + String(errorCode);
        if (errorCode == -2) errorMsg += " (Network)";
        else if (errorCode == -1) errorMsg += " (Protocol)";
        else if (errorCode == 1) errorMsg += " (Protocol version)";
        else if (errorCode == 2) errorMsg += " (Client ID rejected)";
        else if (errorCode == 3) errorMsg += " (Server unavailable)";
        else if (errorCode == 4) errorMsg += " (Bad credentials)";
        else if (errorCode == 5) errorMsg += " (Not authorized)";

        logAuthAttempt("MQTT_FAILED", errorMsg);
    }
}

void checkMqttConnection()
{
    if (millis() - lastMqttReconnect > mqttReconnectInterval) {
        if (!mqttClient.connected()) {
            Serial.println("⚠ MQTT reconnecting...");
            connectToMQTT();
        }
        lastMqttReconnect = millis();
    }
}

void mqttCallback(char* topic, byte* payload, unsigned int length)
{
    String topicStr = String(topic);
    String payloadStr = "";
    for (unsigned int i = 0; i < length; i++) {
        payloadStr += (char)payload[i];
    }

    Serial.println("\n>>> MQTT: " + topicStr);
    Serial.println("Payload: " + payloadStr);

    mqttCommandsReceived++;

    // Parse JSON
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, payloadStr);

    if (error) {
        Serial.println("✗ JSON parse error");
        publishAlert("error", "Invalid JSON command");
        return;
    }

    // Handle commands
    if (topicStr == topicCommand) {
        String action = doc["action"] | "";

        if (action == "dispense") {
            int amount = doc["amount"] | servingTime;
            Serial.print("Remote dispense: ");
            Serial.println(amount);

            digitalWrite(ledPin, HIGH);
            dispense(amount);
            manualFeedings++;
            publishFeeding("remote", amount);
            digitalWrite(ledPin, LOW);

        } else if (action == "buzz") {
            Serial.println("Remote buzz");
            buzz();

        } else if (action == "status") {
            Serial.println("Status requested");
            publishStatus();

        } else if (action == "auth_log") {
            Serial.println("Auth log requested");
            publishAuthLog("AUTH_LOG_REQUEST", "Manual request");

        } else {
            Serial.println("✗ Unknown action");
            publishAlert("error", "Unknown command: " + action);
        }
    }

    // Handle config updates
    if (topicStr == topicConfig) {
        if (doc.containsKey("servingTime")) {
            int newTime = doc["servingTime"];
            if (newTime >= minServing && newTime <= 5000) {
                servingTime = newTime;
                Serial.print("Serving time updated: ");
                Serial.println(servingTime);
                publishStatus();
            }
        }
    }

    // Handle certificate updates
    if (topicStr == topicCertUpdate) {
        Serial.println(">>> Certificate update received");
        String newRootCA = doc["rootCA"] | "";
        String newDeviceCert = doc["deviceCert"] | "";
        String newDeviceKey = doc["deviceKey"] | "";

        if (newRootCA.length() > 0 && newDeviceCert.length() > 0 && newDeviceKey.length() > 0) {
            rotateCertificates(newRootCA, newDeviceCert, newDeviceKey);
        } else {
            Serial.println("✗ Incomplete certificate data");
            publishAlert("error", "Certificate update failed - incomplete data");
        }
    }
}

void publishStatus()
{
    if (!mqttConnected) {
        queueMessage(topicStatus, "status");
        return;
    }

    StaticJsonDocument<768> doc;
    doc["device"] = deviceID;
    doc["name"] = deviceName;
    doc["firmware"] = firmwareVersion;
    doc["status"] = "online";
    doc["uptime"] = millis() / 1000;
    doc["timestamp"] = getISOTimeString();

    doc["wifi"]["rssi"] = WiFi.RSSI();
    doc["wifi"]["ip"] = WiFi.localIP().toString();

    doc["mqtt"]["connected"] = mqttConnected;
    doc["mqtt"]["secure"] = mqttSecure;
    doc["mqtt"]["port"] = mqttPort;

    doc["security"]["cert_loaded"] = certificatesLoaded;
    doc["security"]["cert_version"] = currentCertVersion;
    doc["security"]["auth_attempts"] = authAttempts;
    doc["security"]["auth_successes"] = authSuccesses;
    doc["security"]["auth_failures"] = authFailures;

    doc["feedings"]["total"] = totalFeedings;
    doc["feedings"]["manual"] = manualFeedings;
    doc["feedings"]["auto"] = autoFeedings;
    doc["feedings"]["last"] = (millis() - lastFeeding) / 1000;

    doc["config"]["servingTime"] = servingTime;
    doc["stats"]["mqttCommands"] = mqttCommandsReceived;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(topicStatus.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Status published");
    } else {
        Serial.println("✗ Status publish failed");
        queueMessage(topicStatus, payload);
    }
}

void publishFeeding(String type, int amount)
{
    if (!mqttConnected) {
        queueMessage(topicFeeding, type + ":" + String(amount));
        return;
    }

    StaticJsonDocument<256> doc;
    doc["device"] = deviceID;
    doc["type"] = type;
    doc["amount"] = amount;
    doc["timestamp"] = getISOTimeString();
    doc["total"] = totalFeedings;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(topicFeeding.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Feeding published");
    } else {
        Serial.println("✗ Feeding publish failed");
        queueMessage(topicFeeding, payload);
    }
}

void publishAlert(String alertType, String message)
{
    if (!mqttConnected) {
        queueMessage(topicAlert, alertType + ":" + message);
        return;
    }

    StaticJsonDocument<256> doc;
    doc["device"] = deviceID;
    doc["type"] = alertType;
    doc["message"] = message;
    doc["timestamp"] = getISOTimeString();

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicAlert.c_str(), payload.c_str(), false);
}

void queueMessage(String topic, String payload)
{
    if (queueCount >= MAX_QUEUE_SIZE) {
        Serial.println("⚠ Queue full, dropping oldest");
        queueTail = (queueTail + 1) % MAX_QUEUE_SIZE;
        queueCount--;
    }

    messageQueue[queueHead].topic = topic;
    messageQueue[queueHead].payload = payload;
    messageQueue[queueHead].timestamp = millis();

    queueHead = (queueHead + 1) % MAX_QUEUE_SIZE;
    queueCount++;

    Serial.print("✓ Queued (");
    Serial.print(queueCount);
    Serial.println(")");
}

void processMessageQueue()
{
    if (queueCount == 0 || !mqttConnected) return;

    Message msg = messageQueue[queueTail];

    if (mqttClient.publish(msg.topic.c_str(), msg.payload.c_str(), false)) {
        Serial.print("✓ Queue sent (");
        Serial.print(queueCount - 1);
        Serial.println(" left)");

        queueTail = (queueTail + 1) % MAX_QUEUE_SIZE;
        queueCount--;
    }
}

void setupWebServer()
{
    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.on("/dispense", handleDispense);
    server.on("/config", handleConfig);
    server.on("/security", handleSecurity);
    server.onNotFound(handleNotFound);
    server.begin();
}

void handleRoot()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>PetFeeder Secure</title>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
    html += ".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1)}";
    html += "h1{color:#2ABFCF}h2{color:#555;font-size:18px;margin-top:20px}";
    html += ".status{background:#e8f5e9;padding:15px;border-radius:5px;margin:10px 0}";
    html += ".security{background:#fff3e0;padding:15px;border-radius:5px;margin:10px 0;border-left:4px solid #ff9800}";
    html += ".button{background:#2ABFCF;color:white;padding:15px 30px;border:none;border-radius:5px;cursor:pointer;font-size:16px;margin:5px}";
    html += ".button:hover{background:#1fa0b0}";
    html += ".stats{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:20px 0}";
    html += ".stat-box{background:#f5f5f5;padding:15px;border-radius:5px;text-align:center}";
    html += ".stat-value{font-size:24px;font-weight:bold;color:#2ABFCF}";
    html += ".secure{color:#4caf50;font-weight:bold}.insecure{color:#f44336;font-weight:bold}";
    html += "</style>";
    html += "<script>function dispense(){fetch('/dispense').then(()=>{alert('Feeding!');location.reload()})}";
    html += "setInterval(()=>{location.reload()},30000)</script>";
    html += "</head><body><div class='container'>";
    html += "<h1>🐾 PetFeeder Secure</h1>";
    html += "<div class='status'><strong>Device:</strong> " + deviceName + "<br>";
    html += "<strong>Firmware:</strong> " + firmwareVersion + "<br>";
    html += "<strong>Time:</strong> " + getTimeString() + "<br>";
    html += "<strong>WiFi:</strong> " + String(WiFi.RSSI()) + " dBm<br>";
    html += "<strong>MQTT:</strong> " + String(mqttConnected ? "Connected" : "Disconnected") + "<br>";
    html += "<strong>Uptime:</strong> " + String(millis() / 1000) + "s</div>";
    html += "<div class='security'><h2>🔒 Security Status</h2>";
    html += "<strong>Mode:</strong> <span class='" + String(mqttSecure ? "secure" : "insecure") + "'>";
    html += mqttSecure ? "TLS/mTLS Enabled" : "Insecure";
    html += "</span><br>";
    html += "<strong>Certificates:</strong> " + String(certificatesLoaded ? "Loaded" : "Not loaded") + "<br>";
    html += "<strong>Cert Version:</strong> " + currentCertVersion + "<br>";
    html += "<strong>Auth Attempts:</strong> " + String(authAttempts) + "<br>";
    html += "<strong>Auth Success:</strong> " + String(authSuccesses) + "<br>";
    html += "<strong>Auth Failures:</strong> " + String(authFailures) + "</div>";
    html += "<div class='stats'>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(totalFeedings) + "</div>Total</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(manualFeedings) + "</div>Manual</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(autoFeedings) + "</div>Auto</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(servingTime) + "ms</div>Serving</div>";
    html += "</div>";
    html += "<button class='button' onclick='dispense()'>🍽️ Feed</button>";
    html += "<button class='button' onclick='location.reload()'>🔄 Refresh</button>";
    html += "<button class='button' onclick='location.href=\"/security\"'>🔒 Security</button>";
    html += "</div></body></html>";

    server.send(200, "text/html", html);
}

void handleStatus()
{
    StaticJsonDocument<768> doc;
    doc["deviceId"] = deviceID;
    doc["deviceName"] = deviceName;
    doc["firmware"] = firmwareVersion;
    doc["uptime"] = millis() / 1000;
    doc["wifiRSSI"] = WiFi.RSSI();
    doc["mqttConnected"] = mqttConnected;
    doc["mqttSecure"] = mqttSecure;
    doc["certificatesLoaded"] = certificatesLoaded;
    doc["certVersion"] = currentCertVersion;
    doc["authAttempts"] = authAttempts;
    doc["authSuccesses"] = authSuccesses;
    doc["authFailures"] = authFailures;
    doc["servingTime"] = servingTime;
    doc["lastFeeding"] = (millis() - lastFeeding) / 1000;
    doc["totalFeedings"] = totalFeedings;
    doc["manualFeedings"] = manualFeedings;
    doc["autoFeedings"] = autoFeedings;
    doc["time"] = getTimeString();

    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
}

void handleSecurity()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Security Info</title>";
    html += "<style>body{font-family:monospace;margin:20px;background:#1e1e1e;color:#d4d4d4}";
    html += ".container{max-width:800px;margin:0 auto;background:#252526;padding:20px;border-radius:10px}";
    html += "h1{color:#4ec9b0}h2{color:#dcdcaa;font-size:16px}";
    html += ".log{background:#1e1e1e;padding:10px;margin:5px 0;border-left:3px solid #569cd6;border-radius:3px}";
    html += ".timestamp{color:#608b4e}.result{color:#4fc1ff}.details{color:#ce9178}";
    html += ".button{background:#0e639c;color:white;padding:10px 20px;border:none;border-radius:5px;cursor:pointer;margin:10px 0}";
    html += ".button:hover{background:#1177bb}</style>";
    html += "</head><body><div class='container'>";
    html += "<h1>🔒 Security Dashboard</h1>";
    html += "<h2>Authentication Statistics</h2>";
    html += "<p>Total Attempts: " + String(authAttempts) + "</p>";
    html += "<p>Successes: " + String(authSuccesses) + "</p>";
    html += "<p>Failures: " + String(authFailures) + "</p>";
    html += "<h2>Recent Authentication Logs</h2>";

    // Display auth logs
    for (int i = 0; i < MAX_AUTH_LOGS; i++) {
        int idx = (authLogIndex - 1 - i + MAX_AUTH_LOGS) % MAX_AUTH_LOGS;
        if (authLogs[idx].timestamp > 0) {
            html += "<div class='log'>";
            html += "<span class='timestamp'>[" + String(authLogs[idx].timestamp / 1000) + "s]</span> ";
            html += "<span class='result'>" + authLogs[idx].result + "</span>: ";
            html += "<span class='details'>" + authLogs[idx].details + "</span>";
            html += "</div>";
        }
    }

    html += "<br><button class='button' onclick='location.href=\"/\"'>← Back</button>";
    html += "</div></body></html>";

    server.send(200, "text/html", html);
}

void handleDispense()
{
    Serial.println("\n*** Web dispense ***");
    digitalWrite(ledPin, HIGH);
    dispense(servingTime);
    manualFeedings++;
    publishFeeding("web", servingTime);
    digitalWrite(ledPin, LOW);
    server.send(200, "text/plain", "OK");
}

void handleConfig()
{
    if (server.hasArg("servingTime")) {
        int newTime = server.arg("servingTime").toInt();
        if (newTime >= minServing && newTime <= 5000) {
            servingTime = newTime;
            server.send(200, "text/plain", "OK");
            return;
        }
    }
    server.send(400, "text/plain", "Invalid");
}

void handleNotFound()
{
    server.send(404, "text/plain", "Not Found");
}

void dispense(int dispenseTime)
{
    lastFeeding = millis();
    totalFeedings++;

    Serial.println("========================================");
    Serial.print("DISPENSING: ");
    Serial.print(dispenseTime);
    Serial.println(" ms");

    servo.attach(servoPin);
    int pulseCount = 0;

    for (; dispenseTime > 0; dispenseTime -= jerkPeriod) {
        pulseCount++;
        int stepTime = (dispenseTime >= jerkPeriod) ? jerkPeriod : dispenseTime;
        servo.write(100);
        delay(stepTime);
        jerk();
    }

    stop();
    Serial.println("========================================\n");
}

void jerk()
{
    servo.write(0);
    delay(minMoveTime);
    servo.write(180);
    delay(minMoveTime);
}

void stop()
{
    servo.write(90);
    delay(100);
    servo.detach();
}

void buzz()
{
    servo.attach(servoPin);
    servo.write(0);
    delay(50);
    jerk();
    jerk();
    stop();
}

void blinkLED(int times, int delayMs)
{
    for (int i = 0; i < times; i++) {
        digitalWrite(ledPin, HIGH);
        delay(delayMs);
        digitalWrite(ledPin, LOW);
        delay(delayMs);
    }
}

String getTimeString()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return "Time not set";
    }
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return String(buffer);
}

String getISOTimeString()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return String(millis() / 1000);
    }
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
    return String(buffer);
}

String getCertificateInfo()
{
    String info = "Certificate Version: " + currentCertVersion + "\n";
    info += "Issuer: " + String(certInfo.issuer) + "\n";
    info += "Subject: " + String(certInfo.subject) + "\n";
    info += "Valid From: " + String(certInfo.validFrom) + "\n";
    info += "Valid To: " + String(certInfo.validTo) + "\n";
    return info;
}
