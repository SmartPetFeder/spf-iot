/*
 * PetFeeder - Arduino Nano ESP32 with MQTT Integration & Security
 *
 * Version: 6.0.0-secure
 * IOT-008: Device Authentication & Security
 *
 * Hardware: Arduino Nano ESP32
 * Features:
 * - Servo-based food dispensing
 * - BLE WiFi provisioning (no hardcoded credentials!)
 * - MQTT cloud connectivity with X.509 certificate authentication
 * - mTLS (mutual TLS) for secure communication
 * - Real-time status publishing
 * - Remote command execution via MQTT
 * - Offline message buffering
 * - Web interface for local monitoring
 * - NTP time synchronization
 * - Certificate management and rotation
 * - Authentication logging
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
 * - Publish: petfeeder/{device_id}/auth (NEW)
 * - Subscribe: petfeeder/{device_id}/command
 * - Subscribe: petfeeder/{device_id}/config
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
#include "config.h"  // WiFi credentials and configuration

// Time definitions
#define second 1000
#define minute 60000
#define hour 3600000

// Firmware version
const String firmwareVersion = "6.0.0-hivemq-cloud";

// BLE UUIDs
#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID_SSID         "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_PASSWORD     "1c95d5e3-d8f7-413a-bf3d-7a2e5d7be87e"
#define CHAR_UUID_MQTT_BROKER  "2d71f5a1-8a4c-4c5e-9f3d-6e8b7c9d0e1f"
#define CHAR_UUID_MQTT_PORT    "3e82f6b2-9b5d-5d6f-af4e-7f9c8dad1f2a"
#define CHAR_UUID_MQTT_USER    "4f93a7c3-ac6e-6e7a-ba5f-8aad9ebe2a3b"
#define CHAR_UUID_MQTT_PASS    "5aa4b8d4-bd7f-7f8b-cb6a-9bbe0fcf3b4c"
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
String wifiSSID = WIFI_SSID;
String wifiPassword = WIFI_PASSWORD;
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 30000;
int wifiRetryCount = 0;
const int maxWifiRetries = 5;

// MQTT with secure client
WiFiClientSecure espClient;
PubSubClient mqttClient(espClient);
bool mqttConnected = false;
bool mqttConfigured = false;
bool mqttSecure = MQTT_SECURE;
String mqttBroker = MQTT_BROKER;
int mqttPort = MQTT_PORT;
String mqttUser = MQTT_USER;
String mqttPass = MQTT_PASSWORD;
unsigned long lastMqttReconnect = 0;
const unsigned long mqttReconnectInterval = 5000;
unsigned long lastStatusPublish = 0;
const unsigned long statusPublishInterval = 30000;

// MQTT Topics
String topicStatus = "";
String topicFeeding = "";
String topicAlert = "";
String topicCommand = "";
String topicConfig = "";
String topicLWT = "";
String topicAuth = "";

// Security
unsigned long authAttempts = 0;
unsigned long authSuccesses = 0;
unsigned long authFailures = 0;
unsigned long lastAuthAttempt = 0;
bool certificatesLoaded = false;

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
const char* ntpServer = NTP_SERVER;
const long gmtOffset_sec = TIMEZONE_OFFSET;
const int daylightOffset_sec = 0;

// Statistics
unsigned long totalFeedings = 0;
unsigned long manualFeedings = 0;
unsigned long autoFeedings = 0;
unsigned long mqttCommandsReceived = 0;

// Device info
String deviceID = "";
String deviceName = "";

// Function prototypes
void loadConfiguration();
void saveWiFiCredentials(String ssid, String password);
void saveMqttCredentials(String broker, int port, String user, String pass);
void clearConfiguration();
void checkFactoryReset();
void startBLEConfigMode();
void stopBLEConfigMode();
void connectToWiFi();
void checkWiFiConnection();
void loadCertificates();
void connectToMQTT();
void checkMqttConnection();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void publishStatus();
void publishFeeding(String type, int amount);
void publishAlert(String alertType, String message);
void publishAuthEvent(String event, String details);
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

// BLE Callbacks
class ServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("BLE client connected");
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
                        saveMqttCredentials(mqttBroker, mqttPort, mqttUser, mqttPass);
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
                            loadCertificates();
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
    delay(5000);
    Serial.println("\n\n========================================");
    Serial.println("PetFeeder - Nano ESP32 with Security");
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
    topicCommand = "petfeeder/" + deviceID + "/command";
    topicConfig = "petfeeder/" + deviceID + "/config";
    topicLWT = "petfeeder/" + deviceID + "/lwt";
    topicAuth = "petfeeder/" + deviceID + "/auth";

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

    if (wifiConfigured) {
        Serial.println("\n>>> Found WiFi credentials");
        connectToWiFi();

        if (wifiConnected) {
            configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
            delay(2000);
            setupWebServer();

            Serial.print(">>> Web: http://");
            Serial.println(WiFi.localIP());

            // Load certificates and connect to MQTT if configured
            if (mqttConfigured) {
                Serial.println("\n>>> Found MQTT credentials");
                loadCertificates();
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
    Serial.println(" ms\n");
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
    // Load WiFi from preferences first, then fall back to config.h
    String storedSSID = preferences.getString("ssid", "");
    String storedPassword = preferences.getString("password", "");

    if (storedSSID.length() > 0) {
        wifiSSID = storedSSID;
        wifiPassword = storedPassword;
        wifiConfigured = true;
        Serial.println("WiFi loaded from preferences");
    } else if (String(WIFI_SSID).length() > 0) {
        // Use config.h values
        wifiConfigured = true;
        Serial.println("WiFi loaded from config.h");
    }

    // Load MQTT from preferences first, then fall back to config.h
    String storedBroker = preferences.getString("mqtt_broker", "");

    if (storedBroker.length() > 0) {
        mqttBroker = storedBroker;
        mqttPort = preferences.getInt("mqtt_port", 8883);
        mqttUser = preferences.getString("mqtt_user", "");
        mqttPass = preferences.getString("mqtt_pass", "");
        mqttConfigured = true;
        Serial.println("MQTT loaded from preferences");
    } else if (String(MQTT_BROKER).length() > 0) {
        // Use config.h values (already initialized at startup)
        mqttConfigured = true;
        Serial.println("MQTT loaded from config.h");
    }

    if (wifiConfigured) {
        Serial.print("WiFi SSID: ");
        Serial.println(wifiSSID);
    }
    if (mqttConfigured) {
        Serial.print("MQTT Broker: ");
        Serial.print(mqttBroker);
        Serial.print(":");
        Serial.println(mqttPort);
    }
}

void saveWiFiCredentials(String ssid, String password)
{
    preferences.putString("ssid", ssid);
    preferences.putString("password", password);
    wifiConfigured = true;
    Serial.println("✓ WiFi credentials saved");
}

void saveMqttCredentials(String broker, int port, String user, String pass)
{
    preferences.putString("mqtt_broker", broker);
    preferences.putInt("mqtt_port", port);
    preferences.putString("mqtt_user", user);
    preferences.putString("mqtt_pass", pass);
    mqttConfigured = true;
    Serial.println("✓ MQTT credentials saved");
}

void clearConfiguration()
{
    preferences.clear();
    wifiConfigured = false;
    mqttConfigured = false;
    Serial.println("✓ Configuration cleared");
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
    }
}

void connectToWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

    Serial.print("Connecting WiFi");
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
    } else {
        wifiConnected = false;
        Serial.println("✗ WiFi failed");
    }
}

void checkWiFiConnection()
{
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiConnected) {
            Serial.println("\n⚠ WiFi lost!");
            wifiConnected = false;
            mqttConnected = false;
        }

        wifiRetryCount++;
        if (wifiRetryCount >= 3) {
            Serial.println(">>> Reconnecting WiFi");
            WiFi.disconnect();
            delay(1000);
            connectToWiFi();
            wifiRetryCount = 0;

            if (wifiConnected && mqttConfigured) {
                loadCertificates();
                connectToMQTT();
            }
        }
    } else {
        if (!wifiConnected) {
            Serial.println("✓ WiFi back");
            wifiConnected = true;
        }
        wifiRetryCount = 0;
    }
}

void loadCertificates()
{
    Serial.println("\n>>> Loading certificates...");

    // HiveMQ Cloud uses TLS with username/password authentication
    // We only need the CA certificate for server verification (not mTLS)
    espClient.setCACert(rootCA);

    // Note: Device certificate and private key are NOT needed for HiveMQ Cloud
    // HiveMQ Cloud uses username/password authentication, not client certificates

    certificatesLoaded = true;
    Serial.println("✓ CA Certificate loaded (server verification only)");
    Serial.println("✓ Using username/password authentication for HiveMQ Cloud");

    publishAuthEvent("cert_loaded", "CA certificate loaded for HiveMQ Cloud TLS");
}

void connectToMQTT()
{
    if (!wifiConnected) return;

    Serial.print("Connecting MQTT: ");
    Serial.print(mqttBroker);
    Serial.print(":");
    Serial.println(mqttPort);

    authAttempts++;
    lastAuthAttempt = millis();

    publishAuthEvent("auth_attempt", "Attempting MQTT connection with TLS (username/password)");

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
        authSuccesses++;
        Serial.println("✓ MQTT connected with TLS (username/password)");

        publishAuthEvent("auth_success", "TLS authentication successful (HiveMQ Cloud)");

        // Subscribe to command topics
        mqttClient.subscribe(topicCommand.c_str(), 1);
        mqttClient.subscribe(topicConfig.c_str(), 1);
        Serial.println("✓ Subscribed to commands");

        // Publish online status
        publishStatus();
        publishAlert("info", "Device online - Secure connection");

        blinkLED(2, 150);
    } else {
        mqttConnected = false;
        authFailures++;
        Serial.print("✗ MQTT failed, rc=");
        Serial.println(mqttClient.state());

        String errorDetails = "MQTT connection failed - code: " + String(mqttClient.state());
        publishAuthEvent("auth_failure", errorDetails);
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
    StaticJsonDocument<256> doc;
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
}

void publishStatus()
{
    if (!mqttConnected) {
        queueMessage(topicStatus, "status");
        return;
    }

    StaticJsonDocument<512> doc;
    doc["device"] = deviceID;
    doc["name"] = deviceName;
    doc["firmware"] = firmwareVersion;
    doc["status"] = "online";
    doc["uptime"] = millis() / 1000;
    doc["timestamp"] = getISOTimeString();
    doc["wifi"]["rssi"] = WiFi.RSSI();
    doc["wifi"]["ip"] = WiFi.localIP().toString();
    doc["mqtt"]["connected"] = mqttConnected;
    doc["mqtt"]["secure"] = certificatesLoaded;
    doc["feedings"]["total"] = totalFeedings;
    doc["feedings"]["manual"] = manualFeedings;
    doc["feedings"]["auto"] = autoFeedings;
    doc["feedings"]["last"] = (millis() - lastFeeding) / 1000;
    doc["config"]["servingTime"] = servingTime;
    doc["stats"]["mqttCommands"] = mqttCommandsReceived;
    doc["security"]["authAttempts"] = authAttempts;
    doc["security"]["authSuccesses"] = authSuccesses;
    doc["security"]["authFailures"] = authFailures;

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

void publishAuthEvent(String event, String details)
{
    if (!mqttConnected && !bleConfigMode) {
        // Queue for later if we're not in config mode
        queueMessage(topicAuth, event + ":" + details);
        return;
    }

    if (!mqttConnected) return;

    StaticJsonDocument<256> doc;
    doc["device"] = deviceID;
    doc["event"] = event;
    doc["details"] = details;
    doc["timestamp"] = getISOTimeString();
    doc["certVersion"] = certInfo.version;
    doc["authAttempts"] = authAttempts;
    doc["authSuccesses"] = authSuccesses;
    doc["authFailures"] = authFailures;

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicAuth.c_str(), payload.c_str(), false);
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
    html += "<title>PetFeeder Control Panel</title>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
    html += ".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1)}";
    html += "h1{color:#2ABFCF}.status{background:#e8f5e9;padding:15px;border-radius:5px;margin:10px 0}";
    html += ".button{background:#2ABFCF;color:white;padding:15px 30px;border:none;border-radius:5px;cursor:pointer;font-size:16px;margin:5px}";
    html += ".button:hover{background:#1fa0b0}.stats{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:20px 0}";
    html += ".stat-box{background:#f5f5f5;padding:15px;border-radius:5px;text-align:center}";
    html += ".stat-value{font-size:24px;font-weight:bold;color:#2ABFCF}";
    html += ".secure{color:#4CAF50;font-weight:bold}</style>";
    html += "<script>function dispense(){fetch('/dispense').then(()=>{alert('Feeding!');location.reload()})}";
    html += "setInterval(()=>{location.reload()},30000)</script>";
    html += "</head><body><div class='container'>";
    html += "<h1>🐾 PetFeeder Control Panel 🐾</h1>";
    html += "<div class='status'><strong>Device:</strong> " + deviceName + "<br>";
    html += "<strong>Firmware:</strong> " + firmwareVersion + "<br>";
    html += "<strong>Time:</strong> " + getTimeString() + "<br>";
    html += "<strong>WiFi:</strong> " + String(WiFi.RSSI()) + " dBm<br>";
    html += "<strong>MQTT:</strong> " + String(mqttConnected ? "<span class='secure'>Connected (Secure)</span>" : "Disconnected") + "<br>";
    html += "<strong>Uptime:</strong> " + String(millis() / 1000) + "s</div>";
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

    server.send(200, "text/html; charset=UTF-8", html);
}

void handleStatus()
{
    StaticJsonDocument<512> doc;
    doc["deviceId"] = deviceID;
    doc["deviceName"] = deviceName;
    doc["firmware"] = firmwareVersion;
    doc["uptime"] = millis() / 1000;
    doc["wifiRSSI"] = WiFi.RSSI();
    doc["mqttConnected"] = mqttConnected;
    doc["mqttSecure"] = certificatesLoaded;
    doc["servingTime"] = servingTime;
    doc["lastFeeding"] = (millis() - lastFeeding) / 1000;
    doc["totalFeedings"] = totalFeedings;
    doc["manualFeedings"] = manualFeedings;
    doc["autoFeedings"] = autoFeedings;
    doc["time"] = getTimeString();
    doc["authAttempts"] = authAttempts;
    doc["authSuccesses"] = authSuccesses;
    doc["authFailures"] = authFailures;

    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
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

void handleSecurity()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Security Status</title>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
    html += ".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:10px}";
    html += "h1{color:#2ABFCF}table{width:100%;border-collapse:collapse}";
    html += "td,th{padding:10px;border-bottom:1px solid #ddd;text-align:left}";
    html += ".secure{color:#4CAF50}.insecure{color:#f44336}</style>";
    html += "</head><body><div class='container'>";
    html += "<h1>🔒 Security Status</h1>";
    html += "<table>";
    html += "<tr><th>Parameter</th><th>Value</th></tr>";
    html += "<tr><td>Certificates Loaded</td><td class='" + String(certificatesLoaded ? "secure'>Yes" : "insecure'>No") + "</td></tr>";
    html += "<tr><td>MQTT Port</td><td>" + String(mqttPort) + " " + String(mqttPort == 8883 ? "(Secure)" : "(Check port)") + "</td></tr>";
    html += "<tr><td>Connection Status</td><td class='" + String(mqttConnected ? "secure'>Connected" : "insecure'>Disconnected") + "</td></tr>";
    html += "<tr><td>Certificate Version</td><td>" + String(certInfo.version) + "</td></tr>";
    html += "<tr><td>Issuer</td><td>" + String(certInfo.issuer) + "</td></tr>";
    html += "<tr><td>Subject</td><td>" + String(certInfo.subject) + "</td></tr>";
    html += "<tr><td>Valid From</td><td>" + String(certInfo.validFrom) + "</td></tr>";
    html += "<tr><td>Valid To</td><td>" + String(certInfo.validTo) + "</td></tr>";
    html += "<tr><td>Auth Attempts</td><td>" + String(authAttempts) + "</td></tr>";
    html += "<tr><td>Auth Successes</td><td class='secure'>" + String(authSuccesses) + "</td></tr>";
    html += "<tr><td>Auth Failures</td><td class='insecure'>" + String(authFailures) + "</td></tr>";
    html += "<tr><td>Last Auth Attempt</td><td>" + String((millis() - lastAuthAttempt) / 1000) + "s ago</td></tr>";
    html += "</table>";
    html += "<br><button class='button' onclick='location.href=\"/\"' style='background:#2ABFCF;color:white;padding:10px 20px;border:none;border-radius:5px;cursor:pointer'>← Back</button>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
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
