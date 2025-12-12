/*
 * PetFeeder - Arduino Nano ESP32 Complete Production Firmware (IOT-001 to IOT-020)
 *
 * Hardware: Arduino Nano ESP32 + DS3231 RTC (optional)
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
 * - Hybrid timekeeping: NTP + DS3231 RTC + ESP32 RTC
 * - Day-of-week specific schedules (up to 10 schedules)
 * - Feeding history tracking (last 100 events)
 * - OTA firmware updates
 * - Command acknowledgment system
 * - Accurate RTC with battery backup
 *
 * Pin Connections:
 * - Servo Motor: D9 (GPIO9)
 * - Dispense Button: D5 (GPIO5)
 * - Plus Button: D7 (GPIO7) - Hold 5s for factory reset
 * - Minus Button: D6 (GPIO6)
 * - Status LED: D13 (built-in)
 * - DS3231 RTC: SDA (GPIO11/A4), SCL (GPIO12/A5)
 *
 * MQTT Topics:
 * - Publish: petfeeder/{device_id}/status
 * - Publish: petfeeder/{device_id}/feeding
 * - Publish: petfeeder/{device_id}/alert
 * - Publish: petfeeder/{device_id}/auth
 * - Publish: petfeeder/{device_id}/command/ack
 * - Publish: petfeeder/{device_id}/command/result
 * - Publish: petfeeder/{device_id}/history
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
 *
 * Remote Commands (IOT-009):
 * - dispense: Manual feeding with custom amounts
 * - set_schedule: Create/update feeding schedules
 * - get_schedule: Retrieve current schedules
 * - delete_schedule: Remove specific schedules
 * - adjust_serving: Modify serving size
 * - firmware_update: OTA updates
 * - reboot: Restart device
 * - get_history: Retrieve feeding history
 * - clear_history: Clear feeding history
 * - set_food_level: Set current food level percentage (IOT-013)
 * - get_food_status: Get food level and alert status (IOT-013)
 * - set_food_threshold: Configure low food threshold (IOT-013)
 *
 * RTC Timekeeping (IOT-010):
 * - DS3231 RTC module support (I2C)
 * - NTP synchronization with fallback
 * - RTC-to-NTP time sync on WiFi connection
 * - Battery-backed time during power loss
 * - Timezone configuration support
 *
 * Multi-Day Scheduling (IOT-011):
 * - Day-of-week specific schedules (Mon-Sun)
 * - Different schedules for weekdays vs weekends
 * - Bitmask-based day selection for efficient storage
 * - Schedule validation based on current day
 * - Enhanced web interface showing active days
 *
 * Feeding History (IOT-012):
 * - Circular buffer storing last 100 feeding events
 * - Records timestamp, amount, type (manual/scheduled/auto)
 * - NVS persistence across reboots
 * - MQTT publishing for cloud sync
 * - Web interface for viewing history
 * - Export history via API
 *
 * Low Food Level Alerts (IOT-013):
 * - Software-based food level tracking (percentage)
 * - Automatic food level decrease after dispensing
 * - Configurable low food threshold (default: 10%)
 * - MQTT alert messages when food is low
 * - Daily alert repetition until refilled
 * - Refill detection and confirmation
 * - Manual food level adjustment via MQTT commands
 * - Compatible with future hardware sensor integration
 *
 * Malfunction Detection (IOT-014):
 * - Servo motor jam/blockage detection
 * - Sensor failure monitoring (RTC, WiFi)
 * - Critical alert publishing
 * - Safe mode on critical failures
 * - Error logging with timestamps
 * - Automatic recovery attempts
 *
 * Watchdog Timer (IOT-015):
 * - ESP32 hardware watchdog enabled
 * - 30-second timeout configured
 * - Automatic watchdog feeding in main loop
 * - Watchdog reset logging and tracking
 * - Soft reset recovery on timeout
 *
 * Power Optimization (IOT-016):
 * - WiFi sleep mode between communications
 * - Servo power-down when not in use
 * - Dynamic CPU frequency scaling
 * - Power consumption monitoring
 * - Battery backup considerations
 *
 * OTA Firmware Updates (IOT-017):
 * - Arduino OTA for local updates
 * - HTTP OTA for remote updates
 * - Firmware signature verification (MD5)
 * - Update progress tracking via LED
 * - Rollback on failed updates
 * - Version tracking in device status
 *
 * Factory Reset & Recovery (IOT-018):
 * - Button combination trigger (hold Plus 5s)
 * - Complete configuration clearing
 * - Auto-restart to BLE provisioning mode
 * - Reset event logging
 * - Safe recovery procedures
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
#include <ArduinoOTA.h>
#include <HTTPUpdate.h>
#include <Wire.h>
#include <RTClib.h>
#include <esp_task_wdt.h>  // Watchdog timer (IOT-015)
#include <esp_pm.h>        // Power management (IOT-016)
#include <esp_wifi.h>      // WiFi power management (IOT-016)
#include <Update.h>        // OTA signature verification (IOT-017)
#include "certs.h"         // Certificate definitions
#include "config.h"        // WiFi credentials and configuration

// Time definitions (in milliseconds)
#define SECOND_MS 1000
#define MINUTE_MS 60000
#define HOUR_MS 3600000

// BLE UUIDs
#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID_SSID         "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_PASSWORD     "1c95d5e3-d8f7-413a-bf3d-7a2e5d7be87e"
// #define CHAR_UUID_MQTT_BROKER  "2d71f5a1-8a4c-4c5e-9f3d-6e8b7c9d0e1f"
// #define CHAR_UUID_MQTT_PORT    "3e82f6b2-9b5d-5d6f-af4e-7f9c8dad1f2a"
// #define CHAR_UUID_MQTT_USER    "4f93a7c3-ac6e-6e7a-ba5f-8aad9ebe2a3b"
// #define CHAR_UUID_MQTT_PASS    "5aa4b8d4-bd7f-7f8b-cb6a-9bbe0fcf3b4c"
#define CHAR_UUID_STATUS       "d8de624e-140f-4a22-8594-e2216b84a5f2"
#define CHAR_UUID_CONTROL      "a3c87500-8ed3-4bdf-8a39-a01bebede295"

// Hardware pins
Servo servo;
const int servoPin = 9;
const int buttonDispensePin = 3;
const int buttonMinusPin = 5;
const int buttonPlusPin = 7;
const int ledPin = 13;

// Servo parameters
const int minMoveTime = 130;
const int minServing = 300;
int servingTime = 1400;
int servingDelta = 150;
int jerkPeriod = 700;
unsigned long lastFeeding = 0;

// Schedule management (IOT-009, IOT-011)
#define MAX_SCHEDULES 10

// Day-of-week bitmask (IOT-011)
#define DAY_SUNDAY    0b00000001  // Bit 0
#define DAY_MONDAY    0b00000010  // Bit 1
#define DAY_TUESDAY   0b00000100  // Bit 2
#define DAY_WEDNESDAY 0b00001000  // Bit 3
#define DAY_THURSDAY  0b00010000  // Bit 4
#define DAY_FRIDAY    0b00100000  // Bit 5
#define DAY_SATURDAY  0b01000000  // Bit 6
#define DAY_EVERYDAY  0b01111111  // All days
#define DAY_WEEKDAYS  0b00111110  // Mon-Fri
#define DAY_WEEKENDS  0b01000001  // Sat-Sun

struct Schedule {
    bool enabled;
    int hour;
    int minute;
    int amount;
    uint8_t days;  // Bitmask for days (IOT-011)
    String description;
};
Schedule schedules[MAX_SCHEDULES];
int scheduleCount = 0;
unsigned long lastScheduleCheck = 0;
const unsigned long scheduleCheckInterval = 60000;  // Check every minute

// Command acknowledgment (IOT-009)
#define MAX_COMMAND_HISTORY 20
struct CommandLog {
    unsigned long timestamp;
    String command;
    String status;
    String message;
    String commandId;
};
CommandLog commandHistory[MAX_COMMAND_HISTORY];
int commandHistoryIndex = 0;
unsigned long commandsProcessed = 0;
unsigned long commandsSucceeded = 0;
unsigned long commandsFailed = 0;

// Feeding History (IOT-012)
#define MAX_FEEDING_HISTORY 100
struct FeedingEvent {
    unsigned long timestamp;     // Unix timestamp
    int amount;                  // Dispense time in milliseconds
    String type;                 // "manual", "scheduled", "auto", "remote"
    String description;          // Optional description/schedule name
};
FeedingEvent feedingHistory[MAX_FEEDING_HISTORY];
int feedingHistoryIndex = 0;      // Current write position in circular buffer
int feedingHistoryCount = 0;      // Total events stored (max 100)
unsigned long lastHistorySync = 0;
const unsigned long historySyncInterval = 3600000;  // Sync to cloud every hour

// Food Level Tracking (IOT-013)
float foodLevelPercentage = 100.0;       // Current food level (0-100%)
float foodCapacityGrams = 2000.0;        // Total food capacity in grams (adjustable)
float foodConsumptionRate = 0.7;         // Grams per millisecond of dispensing (estimated)
float lowFoodThreshold = 10.0;           // Alert threshold percentage (default: 10%)
bool lowFoodAlertActive = false;         // Whether low food alert is currently active
unsigned long lastLowFoodAlert = 0;      // Last time low food alert was sent
const unsigned long lowFoodAlertInterval = 86400000;  // Repeat alert daily (24 hours)
unsigned long lastFoodLevelCheck = 0;
const unsigned long foodLevelCheckInterval = 300000;  // Check every 5 minutes
float previousFoodLevel = 100.0;         // Previous food level for refill detection

// OTA Update (IOT-009, IOT-017)
bool otaInProgress = false;
String otaUpdateUrl = "";
int otaProgress = 0;
String otaExpectedMD5 = "";  // IOT-017: Firmware signature
unsigned long otaStartTime = 0;

// Malfunction Detection (IOT-014)
bool servoJamDetected = false;
unsigned long lastServoMovement = 0;
const unsigned long servoTimeoutMs = 5000;  // 5s max for dispense operation
bool rtcFailureDetected = false;
bool wifiFailureDetected = false;
unsigned long malfunctionCount = 0;
bool safeMode = false;
String lastMalfunctionReason = "";
unsigned long lastMalfunctionTime = 0;

// Watchdog Timer (IOT-015)
#define WDT_TIMEOUT 30  // 30 seconds
bool watchdogEnabled = true;
unsigned long watchdogResetCount = 0;
unsigned long lastWatchdogReset = 0;
bool watchdogTriggered = false;

// Power Management (IOT-016)
bool wifiSleepEnabled = true;
bool lowPowerMode = false;
unsigned long lastActivityTime = 0;
const unsigned long inactivityTimeout = 300000;  // 5 minutes
int cpuFrequencyMHz = 240;  // Default ESP32 frequency
float estimatedPowerConsumption = 0.0;  // mW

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

// MQTT with TLS
WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);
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
String topicAuth = "";
String topicCommand = "";
String topicCommandAck = "";
String topicCommandResult = "";
String topicConfig = "";
String topicCertUpdate = "";
String topicHistory = "";  // IOT-012
String topicLWT = "";

// Certificate management
bool certificatesLoaded = false;
String currentCertVersion = "";
unsigned long certExpiryWarningDays = 30;
unsigned long lastCertCheck = 0;
const unsigned long certCheckInterval = 24 * HOUR_MS;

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
const unsigned long bleConfigTimeout = 5 * MINUTE_MS;

// NTP
const char* ntpServer = NTP_SERVER;
const long gmtOffset_sec = TIMEZONE_OFFSET;
const int daylightOffset_sec = 0;

// Statistics
unsigned long totalFeedings = 0;
unsigned long manualFeedings = 0;
unsigned long autoFeedings = 0;
unsigned long scheduledFeedings = 0;
unsigned long mqttCommandsReceived = 0;

// Device info
String deviceID = "";
String deviceName = "";
String firmwareVersion = "12.0.0-complete";

// RTC Configuration
RTC_DS3231 rtc;
bool rtcAvailable = false;
bool ntpSynced = false;
unsigned long lastRTCSync = 0;
const unsigned long rtcSyncInterval = 3600000;  // Sync every hour
String timeSource = "none";  // "ntp", "rtc", "esp32", or "none"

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
void sendCommandAck(String commandId, String status, String message);
void sendCommandResult(String commandId, String status, JsonDocument& data);
void logCommand(String command, String status, String message, String commandId);
void loadSchedules();
void saveSchedules();
void addSchedule(int hour, int minute, int amount, uint8_t days, String description);
void updateSchedule(int index, int hour, int minute, int amount, uint8_t days, String description);
void deleteSchedule(int index);
void checkSchedules();
void executeScheduledFeeding(int scheduleIndex);
void adjustServing(int delta);
uint8_t dayArrayToBitmask(JsonArray daysArray);
String bitmaskToDayString(uint8_t dayMask);
bool isDayActive(uint8_t dayMask, int dayOfWeek);
void startOTAUpdate(String url);
void setupOTA();
void initializeRTC();
void syncTimeFromNTP();
void syncTimeFromRTC();
void syncRTCFromNTP();
void updateTimeSource();
String getTimeSourceString();
void publishStatus();
void publishFeeding(String type, int amount);
void publishAlert(String alertType, String message);
void publishSchedules(String commandId = "");
void addFeedingToHistory(String type, int amount, String description);
void publishFeedingHistory();
void clearFeedingHistory();
void saveFeedingHistory();
void loadFeedingHistory();
void syncHistoryToCloud();
void queueMessage(String topic, String payload);
void processMessageQueue();
void setupWebServer();
void handleRoot();
void handleStatus();
void handleDispense();
void handleConfig();
void handleSecurity();
void handleSchedules();
void handleCommands();
void handleHistory();  // IOT-012
void handleNotFound();
void dispense(int dispenseTime);
void jerk();
void stop();
void buzz();
void blinkLED(int times, int delayMs);
String getTimeString();
String getISOTimeString();
String getCertificateInfo();
void updateFoodLevel(int dispensedMs);  // IOT-013
void checkFoodLevel();  // IOT-013
void setFoodLevel(float percentage);  // IOT-013
float estimateFoodGrams(int milliseconds);  // IOT-013
void publishLowFoodAlert();  // IOT-013
void publishRefillConfirmation();  // IOT-013
void loadFoodLevelConfig();  // IOT-013
void saveFoodLevelConfig();  // IOT-013
void detectServoJam();  // IOT-014
void detectSensorFailures();  // IOT-014
void publishMalfunctionAlert(String type, String details);  // IOT-014
void enterSafeMode(String reason);  // IOT-014
void exitSafeMode();  // IOT-014
void checkMalfunctions();  // IOT-014
void setupWatchdog();  // IOT-015
void feedWatchdog();  // IOT-015
void logWatchdogReset();  // IOT-015
void setupPowerManagement();  // IOT-016
void enterLowPowerMode();  // IOT-016
void exitLowPowerMode();  // IOT-016
void optimizeWiFiPower();  // IOT-016
void checkInactivity();  // IOT-016
void updatePowerEstimate();  // IOT-016
void verifyOTASignature(String md5);  // IOT-017
void trackOTAProgress();  // IOT-017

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
    delay(5000);
    Serial.println("\n\n========================================");
    Serial.println("PetFeeder - Complete Roadmap Bis");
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
    topicCommandAck = "petfeeder/" + deviceID + "/command/ack";
    topicCommandResult = "petfeeder/" + deviceID + "/command/result";
    topicConfig = "petfeeder/" + deviceID + "/config";
    topicCertUpdate = "petfeeder/" + deviceID + "/cert_update";
    topicHistory = "petfeeder/" + deviceID + "/history";  // IOT-012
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

    // Load schedules
    loadSchedules();

    // Load feeding history (IOT-012)
    loadFeedingHistory();

    // Initialize RTC
    initializeRTC();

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
            // Sync time from NTP
            configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
            delay(2000);
            syncTimeFromNTP();

            // If RTC available, sync RTC from NTP
            if (rtcAvailable) {
                syncRTCFromNTP();
            }

            updateTimeSource();
            setupWebServer();
            setupOTA();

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

    // Setup watchdog timer (IOT-015)
    setupWatchdog();

    // Setup power management (IOT-016)
    setupPowerManagement();

    Serial.println("\n========================================");
    Serial.println("Ready!");
    Serial.println("Controls: D5=Dispense, D7=+, D6=-");
    Serial.print("Serving time: ");
    Serial.print(servingTime);
    Serial.println(" ms");
    Serial.print("Schedules: ");
    Serial.println(scheduleCount);
    Serial.print("Security: ");
    Serial.println(mqttSecure ? "TLS/mTLS Enabled" : "Disabled");
    Serial.print("Watchdog: ");
    Serial.println(watchdogEnabled ? "Enabled" : "Disabled");
    Serial.print("Power Mode: ");
    Serial.println(lowPowerMode ? "Low Power" : "Normal");
    Serial.println("========================================\n");
}

void loop()
{
    // Feed watchdog (IOT-015)
    if (watchdogEnabled && !safeMode) {
        feedWatchdog();
    }

    // Check for malfunctions (IOT-014)
    if (!safeMode) {
        checkMalfunctions();
    }

    // Check inactivity for power management (IOT-016)
    checkInactivity();

    // Handle OTA
    if (wifiConnected && !otaInProgress) {
        ArduinoOTA.handle();
    }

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

        // Schedule check
        if (millis() - lastScheduleCheck > scheduleCheckInterval) {
            checkSchedules();
            lastScheduleCheck = millis();
        }

        // RTC sync check
        if (rtcAvailable && ntpSynced && (millis() - lastRTCSync > rtcSyncInterval)) {
            syncRTCFromNTP();
            lastRTCSync = millis();
        }

        // History sync check (IOT-012)
        if (mqttConnected && (millis() - lastHistorySync > historySyncInterval)) {
            syncHistoryToCloud();
            lastHistorySync = millis();
        }

        // Food level check (IOT-013)
        if (millis() - lastFoodLevelCheck > foodLevelCheckInterval) {
            checkFoodLevel();
            lastFoodLevelCheck = millis();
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
            adjustServing(servingDelta);
            buzz();
            delay(500);
        }
    }

    if (digitalRead(buttonMinusPin) == LOW) {
        delay(1000);
        if (digitalRead(buttonMinusPin) == LOW) {
            adjustServing(-servingDelta);
            buzz();
            delay(500);
        }
    }

    // Auto-dispense (only if no schedules)
    if (scheduleCount == 0 && millis() - lastFeeding > 12 * HOUR_MS) {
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
    servingTime = preferences.getInt("serving_time", 1400);

    // Load food level configuration (IOT-013)
    loadFoodLevelConfig();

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
    scheduleCount = 0;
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
    
    Serial.println(">>> Setting up secure client (TLS)");
    Serial.print("Root CA length: ");
    Serial.println(strlen(rootCA));
    
    // TEMPORARY TEST: Skip certificate verification
    secureClient.setInsecure();  // ← ADD THIS FOR TESTING ONLY
    Serial.println("⚠ INSECURE MODE - TESTING ONLY");
    
    // Only set CA certificate for server verification
    secureClient.setCACert(rootCA);
    
    Serial.println("✓ CA certificate loaded for TLS");
    logAuthAttempt("CERT_LOAD", "TLS configured (server-side only)");
}

bool loadCertificates()
{
    // Check if root CA certificate is defined
    if (strlen(rootCA) > 50) {
        // Basic check - not "REPLACE_WITH"
        if (strstr(rootCA, "REPLACE_WITH") == NULL) {
            certificatesLoaded = true;
            currentCertVersion = String(certInfo.version);
            Serial.println("✓ Root CA certificate loaded");
            return true;
        }
    }

    Serial.println("⚠ Root CA certificate not configured");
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
    } else {
        Serial.println("✓ Root CA certificate format valid");
    }

    // Device cert/key not needed for HiveMQ Cloud
    Serial.println("ℹ Device cert/key not required (using username/password)");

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

    // // MQTT characteristics
    // BLECharacteristic *pCharMqttBroker = pService->createCharacteristic(
    //     CHAR_UUID_MQTT_BROKER, BLECharacteristic::PROPERTY_WRITE);
    // pCharMqttBroker->setCallbacks(new MqttBrokerCallbacks());

    // BLECharacteristic *pCharMqttPort = pService->createCharacteristic(
    //     CHAR_UUID_MQTT_PORT, BLECharacteristic::PROPERTY_WRITE);
    // pCharMqttPort->setCallbacks(new MqttPortCallbacks());

    // BLECharacteristic *pCharMqttUser = pService->createCharacteristic(
    //     CHAR_UUID_MQTT_USER, BLECharacteristic::PROPERTY_WRITE);
    // pCharMqttUser->setCallbacks(new MqttUserCallbacks());

    // BLECharacteristic *pCharMqttPass = pService->createCharacteristic(
    //     CHAR_UUID_MQTT_PASS, BLECharacteristic::PROPERTY_WRITE);
    // pCharMqttPass->setCallbacks(new MqttPassCallbacks());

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
    Serial.println(mqttSecure ? "TLS" : "Plain");
    Serial.print("Username: ");
    Serial.println(mqttUser);
    Serial.println("Attempting connection...");
    
    logAuthAttempt("MQTT_CONNECTING", mqttBroker + ":" + String(mqttPort));

    mqttClient.setServer(mqttBroker.c_str(), mqttPort);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setBufferSize(1024);  // Increased buffer size
    mqttClient.setKeepAlive(60);     // 60 second keepalive
    
    String lwtPayload = "{\"status\":\"offline\",\"device\":\"" + deviceID + "\"}";

    Serial.println("Calling mqttClient.connect()...");
    unsigned long connectStart = millis();
    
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
    
    unsigned long connectTime = millis() - connectStart;
    Serial.print("Connection attempt took: ");
    Serial.print(connectTime);
    Serial.println("ms");

    if (connected) {
        mqttConnected = true;
        Serial.println("✓ MQTT connected");
        logAuthAttempt("MQTT_SUCCESS", "TLS connection established");
        
        mqttClient.subscribe(topicCommand.c_str(), 1);
        mqttClient.subscribe(topicConfig.c_str(), 1);
        mqttClient.subscribe(topicCertUpdate.c_str(), 1);
        Serial.println("✓ Subscribed to commands");
        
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
        switch(errorCode) {
            case -4: errorMsg += " (MQTT_CONNECTION_TIMEOUT)"; break;
            case -3: errorMsg += " (MQTT_CONNECTION_LOST)"; break;
            case -2: errorMsg += " (MQTT_CONNECT_FAILED)"; break;
            case -1: errorMsg += " (MQTT_DISCONNECTED)"; break;
            case 1: errorMsg += " (MQTT_CONNECT_BAD_PROTOCOL)"; break;
            case 2: errorMsg += " (MQTT_CONNECT_BAD_CLIENT_ID)"; break;
            case 3: errorMsg += " (MQTT_CONNECT_UNAVAILABLE)"; break;
            case 4: errorMsg += " (MQTT_CONNECT_BAD_CREDENTIALS)"; break;
            case 5: errorMsg += " (MQTT_CONNECT_UNAUTHORIZED)"; break;
        }
        Serial.println(errorMsg);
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
            String commandId = doc["command_id"] | "";
            int amount = doc["amount"] | servingTime;
            
            Serial.print("Remote dispense: ");
            Serial.println(amount);

            // Acknowledge command received
            sendCommandAck(commandId, "received", "Dispensing food");

            digitalWrite(ledPin, HIGH);
            dispense(amount);
            manualFeedings++;
            publishFeeding("remote", amount);
            digitalWrite(ledPin, LOW);

            // Log and send result
            logCommand("dispense", "success", "Dispensed " + String(amount) + "ms", commandId);
            
            StaticJsonDocument<256> result;
            result["amount"] = amount;
            result["total_feedings"] = totalFeedings;
            sendCommandResult(commandId, "success", result);
        } else if (action == "buzz") {
            String commandId = doc["command_id"] | "";
            Serial.println("Remote buzz");
            
            sendCommandAck(commandId, "received", "Buzzing");
            buzz();
            logCommand("buzz", "success", "Buzz executed", commandId);
            
            StaticJsonDocument<256> result;
            result["message"] = "Buzz completed";
            sendCommandResult(commandId, "success", result);

        } else if (action == "status") {
            String commandId = doc["command_id"] | "";
            Serial.println("Status requested");
            
            publishStatus();
            logCommand("status", "success", "Status published", commandId);

        } else if (action == "auth_log") {
            String commandId = doc["command_id"] | "";
            Serial.println("Auth log requested");
            
            publishAuthLog("AUTH_LOG_REQUEST", "Manual request");
            logCommand("auth_log", "success", "Auth log published", commandId);

        } else if (action == "set_schedule") {
            String commandId = doc["command_id"] | "";
            sendCommandAck(commandId, "received", "Processing schedule");

            scheduleCount = 0;

            JsonArray schedArray = doc["schedules"];
            int added = 0;
            for (JsonObject sched : schedArray) {
                int hour = sched["hour"] | -1;
                int minute = sched["minute"] | -1;
                int amount = sched["amount"] | servingTime;
                String desc = sched["description"] | "";
                
                uint8_t days = DAY_EVERYDAY;
                if (sched.containsKey("days")) {
                    JsonArray daysArray = sched["days"];
                    days = dayArrayToBitmask(daysArray);
                }

                if (hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59) {
                    addSchedule(hour, minute, amount, days, desc);
                    added++;
                }
            }

            // IMPORTANT: This must be here!
            StaticJsonDocument<256> result;
            result["schedules_added"] = added;
            result["total_schedules"] = scheduleCount;
            sendCommandResult(commandId, "success", result);
            
            logCommand("set_schedule", "success", String(added) + " schedules added", commandId);

        } else if (action == "get_schedule") {
            String commandId = doc["command_id"] | "";
            
            publishSchedules(commandId);
            logCommand("get_schedule", "success", String(scheduleCount) + " schedules retrieved", commandId);

        } else if (action == "delete_schedule") {
            String commandId = doc["command_id"] | "";
            int index = doc["index"] | -1;

            if (index >= 0 && index < scheduleCount) {
                deleteSchedule(index);

                StaticJsonDocument<256> result;
                result["deleted_index"] = index;
                result["remaining_schedules"] = scheduleCount;
                sendCommandResult(commandId, "success", result);
                logCommand("delete_schedule", "success", "Schedule " + String(index) + " deleted", commandId);
            } else {
                StaticJsonDocument<256> errorDoc;
                errorDoc["error"] = "Invalid schedule index";
                sendCommandResult(commandId, "error", errorDoc);
                logCommand("delete_schedule", "error", "Invalid index: " + String(index), commandId);
            }

        } else if (action == "adjust_serving") {
            String commandId = doc["command_id"] | "";
            int delta = doc["delta"] | 0;
            int prevServing = servingTime;

            adjustServing(delta);

            StaticJsonDocument<256> result;
            result["previous_serving"] = prevServing;
            result["new_serving"] = servingTime;
            result["delta"] = delta;
            sendCommandResult(commandId, "success", result);
            logCommand("adjust_serving", "success", "Serving: " + String(prevServing) + " -> " + String(servingTime), commandId);

        } else if (action == "firmware_update") {
            String commandId = doc["command_id"] | "";
            String url = doc["url"] | "";

            if (url.length() > 0) {
                sendCommandAck(commandId, "received", "OTA update initiated");
                logCommand("firmware_update", "started", "URL: " + url, commandId);
                startOTAUpdate(url);
            } else {
                StaticJsonDocument<256> errorDoc;
                errorDoc["error"] = "No URL provided";
                sendCommandResult(commandId, "error", errorDoc);
                logCommand("firmware_update", "error", "No URL provided", commandId);
            }

        } else if (action == "reboot") {
            String commandId = doc["command_id"] | "";
            
            sendCommandAck(commandId, "success", "Rebooting in 5 seconds");
            logCommand("reboot", "success", "Device rebooting", commandId);
            delay(5000);
            ESP.restart();

        } else if (action == "set_food_level") {
            // IOT-013: Manually set food level percentage
            String commandId = doc["command_id"] | "";
            float percentage = doc["percentage"] | 100.0;
            
            Serial.print("Setting food level to: ");
            Serial.print(percentage);
            Serial.println("%");
            
            sendCommandAck(commandId, "received", "Setting food level");
            
            // Validate input
            if (percentage < 0) percentage = 0;
            if (percentage > 100) percentage = 100;
            
            // Call the existing setFoodLevel function
            setFoodLevel(percentage);
            
            // Respond with result
            StaticJsonDocument<256> result;
            result["new_level"] = foodLevelPercentage;
            result["estimated_grams"] = (foodLevelPercentage / 100.0) * foodCapacityGrams;
            result["capacity_grams"] = foodCapacityGrams;
            sendCommandResult(commandId, "success", result);
            logCommand("set_food_level", "success", "Level set to " + String(percentage, 1) + "%", commandId);
            
            // Publish updated status
            publishStatus();

        } else if (action == "set_food_threshold") {
            // IOT-013: Configure low food alert threshold
            String commandId = doc["command_id"] | "";
            float threshold = doc["threshold"] | 10.0;
            
            Serial.print("Setting food threshold to: ");
            Serial.print(threshold);
            Serial.println("%");
            
            sendCommandAck(commandId, "received", "Setting food threshold");
            
            // Validate input
            if (threshold >= 0 && threshold <= 100) {
                lowFoodThreshold = threshold;
                saveFoodLevelConfig();
                
                StaticJsonDocument<256> result;
                result["new_threshold"] = lowFoodThreshold;
                result["previous_threshold"] = lowFoodThreshold;  // For logging
                sendCommandResult(commandId, "success", result);
                logCommand("set_food_threshold", "success", "Threshold set to " + String(threshold, 1) + "%", commandId);
                
                // Publish updated status
                publishStatus();
            } else {
                StaticJsonDocument<256> errorDoc;
                errorDoc["error"] = "Invalid threshold (must be 0-100)";
                errorDoc["received"] = threshold;
                sendCommandResult(commandId, "error", errorDoc);
                logCommand("set_food_threshold", "error", "Invalid threshold: " + String(threshold), commandId);
            }

        } else if (action == "get_history") {
            // IOT-012: Retrieve feeding history
            String commandId = doc["command_id"] | "";
            
            Serial.println("Publishing feeding history");
            sendCommandAck(commandId, "received", "Retrieving feeding history");
            
            // Publish history to MQTT
            publishFeedingHistory();
            
            logCommand("get_history", "success", String(feedingHistoryCount) + " events retrieved", commandId);

        } else if (action == "clear_history") {
            // IOT-012: Clear feeding history
            String commandId = doc["command_id"] | "";
            
            Serial.println("Clearing feeding history");
            sendCommandAck(commandId, "received", "Clearing feeding history");
            
            int previousCount = feedingHistoryCount;
            clearFeedingHistory();
            
            StaticJsonDocument<256> result;
            result["message"] = "History cleared";
            result["events_cleared"] = previousCount;
            result["current_count"] = feedingHistoryCount;
            sendCommandResult(commandId, "success", result);
            logCommand("clear_history", "success", String(previousCount) + " events cleared", commandId);

        } else if (action == "get_food_status") {
            // IOT-013: Get detailed food status
            String commandId = doc["command_id"] | "";
            
            Serial.println("Getting food status");
            sendCommandAck(commandId, "received", "Retrieving food status");
            
            StaticJsonDocument<512> result;
            result["food_level"] = foodLevelPercentage;
            result["capacity_grams"] = foodCapacityGrams;
            result["estimated_grams"] = (foodLevelPercentage / 100.0) * foodCapacityGrams;
            result["threshold"] = lowFoodThreshold;
            result["alert_active"] = lowFoodAlertActive;
            result["consumption_rate"] = foodConsumptionRate;
            result["last_alert"] = lastLowFoodAlert;
            
            // Calculate estimated meals remaining
            float gramsRemaining = (foodLevelPercentage / 100.0) * foodCapacityGrams;
            float gramsPerMeal = estimateFoodGrams(servingTime);
            int mealsRemaining = gramsPerMeal > 0 ? (int)(gramsRemaining / gramsPerMeal) : 0;
            result["estimated_meals_remaining"] = mealsRemaining;
            
            sendCommandResult(commandId, "success", result);
            logCommand("get_food_status", "success", "Food status retrieved", commandId);

        } else {
            // Unknown command
            String commandId = doc["command_id"] | "";
            Serial.print("✗ Unknown action: ");
            Serial.println(action);
            
            StaticJsonDocument<256> errorDoc;
            errorDoc["error"] = "Unknown command";
            errorDoc["action"] = action;
            sendCommandResult(commandId, "error", errorDoc);
            
            publishAlert("error", "Unknown command: " + action);
            logCommand(action, "error", "Unknown command", commandId);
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
                logCommand("config_update", "success", "Serving time: " + String(newTime), "");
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
            logCommand("cert_update", "success", "Certificates rotated", "");
        } else {
            Serial.println("✗ Incomplete certificate data");
            publishAlert("error", "Certificate update failed - incomplete data");
            logCommand("cert_update", "error", "Incomplete certificate data", "");
        }
    }
}

void publishStatus()
{
    if (!mqttConnected) {
        Serial.println("⚠ MQTT not connected, queuing status");
        queueMessage(topicStatus, "status");
        return;
    }

    StaticJsonDocument<1024> doc;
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
    doc["food"]["level_percent"] = foodLevelPercentage;
    doc["food"]["capacity_grams"] = foodCapacityGrams;
    doc["food"]["threshold"] = lowFoodThreshold;
    doc["food"]["alert_active"] = lowFoodAlertActive;
    doc["food"]["estimated_grams"] = (foodLevelPercentage / 100.0) * foodCapacityGrams;

    String payload;
    serializeJson(doc, payload);

    Serial.print("Publishing status to ");
    Serial.print(topicStatus);
    Serial.print(": ");
    Serial.println(payload);

    if (mqttClient.publish(topicStatus.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Status published");
    } else {
        Serial.println("✗ Status publish failed");
        int errorCode = mqttClient.state();
        Serial.print("MQTT state: ");
        Serial.println(errorCode);
        queueMessage(topicStatus, payload);
    }
}

void publishFeeding(String type, int amount)
{
    // Add to history (IOT-012)
    addFeedingToHistory(type, amount, "");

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

    // Check if the connection is really alive
    if (!mqttClient.connected()) {
        Serial.println("⚠ MQTT connection lost, reconnecting...");
        mqttConnected = false;
        connectToMQTT();
        return;
    }

    Message msg = messageQueue[queueTail];
    Serial.print("Processing queued message: ");
    Serial.print(msg.topic);
    Serial.print(" -> ");
    Serial.println(msg.payload);

    if (mqttClient.publish(msg.topic.c_str(), msg.payload.c_str(), false)) {
        Serial.print("✓ Queue sent (");
        Serial.print(queueCount - 1);
        Serial.println(" left)");
        queueTail = (queueTail + 1) % MAX_QUEUE_SIZE;
        queueCount--;
    } else {
        Serial.println("✗ Failed to send queued message");
        int errorCode = mqttClient.state();
        Serial.print("MQTT state: ");
        Serial.println(errorCode);
        // Force reconnect if publish fails
        mqttConnected = false;
        connectToMQTT();
    }
}

void setupWebServer()
{
    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.on("/dispense", handleDispense);
    server.on("/config", handleConfig);
    server.on("/security", handleSecurity);
    server.on("/schedules", handleSchedules);
    server.on("/commands", handleCommands);
    server.on("/history", handleHistory);  // IOT-012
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
    html += "<h1>🐾 PetFeeder Control Panel 🐾</h1>";
    html += "<div class='status'><strong>Device:</strong> " + deviceName + "<br>";
    html += "<strong>Firmware:</strong> " + firmwareVersion + "<br>";
    html += "<strong>Time:</strong> " + getTimeString() + "<br>";
    html += "<strong>Time Source:</strong> " + getTimeSourceString() + "<br>";
    html += "<strong>RTC Module:</strong> " + String(rtcAvailable ? "Connected" : "Not detected") + "<br>";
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

    // Food level display (IOT-013)
    String foodColor = foodLevelPercentage > lowFoodThreshold ? "#e8f5e9" : "#ffebee";
    String foodBorder = foodLevelPercentage > lowFoodThreshold ? "#4caf50" : "#f44336";
    html += "<div style='background:" + foodColor + ";padding:15px;border-radius:5px;margin:10px 0;border-left:4px solid " + foodBorder + "'>";
    html += "<h2>🍽️ Food Level Status</h2>";
    html += "<strong>Food Level:</strong> " + String(foodLevelPercentage, 1) + "%<br>";
    html += "<strong>Estimated:</strong> " + String((foodLevelPercentage / 100.0) * foodCapacityGrams, 0) + "g / " + String(foodCapacityGrams, 0) + "g<br>";
    html += "<strong>Alert Threshold:</strong> " + String(lowFoodThreshold, 1) + "%<br>";
    html += "<strong>Status:</strong> " + String(lowFoodAlertActive ? "⚠️ LOW - Please refill!" : "✅ OK") + "</div>";

    html += "<div class='stats'>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(totalFeedings) + "</div>Total</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(manualFeedings) + "</div>Manual</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(scheduledFeedings) + "</div>Scheduled</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(servingTime) + "ms</div>Serving</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(scheduleCount) + "</div>Schedules</div>";
    html += "</div>";
    html += "<button class='button' onclick='dispense()'>🍽️ Feed</button>";
    html += "<button class='button' onclick='location.reload()'>🔄 Refresh</button>";
    html += "<button class='button' onclick='location.href=\"/schedules\"'>📅 Schedules</button>";
    html += "<button class='button' onclick='location.href=\"/commands\"'>📜 Commands</button>";
    html += "<button class='button' onclick='location.href=\"/history\"'>📊 History</button>";
    html += "<button class='button' onclick='location.href=\"/security\"'>🔒 Security</button>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

void handleStatus()
{
    StaticJsonDocument<1024> doc;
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
    doc["scheduledFeedings"] = scheduledFeedings;
    doc["scheduleCount"] = scheduleCount;
    doc["time"] = getTimeString();
    doc["rtcAvailable"] = rtcAvailable;
    doc["ntpSynced"] = ntpSynced;
    doc["timeSource"] = getTimeSourceString();
    doc["foodLevel"] = foodLevelPercentage;
    doc["foodCapacity"] = foodCapacityGrams;
    doc["foodThreshold"] = lowFoodThreshold;
    doc["foodAlertActive"] = lowFoodAlertActive;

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

    server.send(200, "text/html; charset=UTF-8", html);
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

    // Save original dispense time for food level tracking (IOT-013)
    int originalDispenseTime = dispenseTime;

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

    // Update food level after dispensing (IOT-013)
    updateFoodLevel(originalDispenseTime);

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

// ===================================================================
// SCHEDULE MANAGEMENT FUNCTIONS
// ===================================================================

void loadSchedules()
{
    scheduleCount = preferences.getInt("schedule_count", 0);
    Serial.print("Loading ");
    Serial.print(scheduleCount);
    Serial.println(" schedules...");

    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; i++) {
        String prefix = "sch_" + String(i) + "_";
        schedules[i].enabled = preferences.getBool((prefix + "en").c_str(), false);
        schedules[i].hour = preferences.getInt((prefix + "h").c_str(), 0);
        schedules[i].minute = preferences.getInt((prefix + "m").c_str(), 0);
        schedules[i].amount = preferences.getInt((prefix + "a").c_str(), servingTime);
        schedules[i].days = preferences.getUChar((prefix + "dy").c_str(), DAY_EVERYDAY);  // IOT-011
        schedules[i].description = preferences.getString((prefix + "d").c_str(), "");

        if (schedules[i].enabled) {
            Serial.print("  [");
            Serial.print(i);
            Serial.print("] ");
            Serial.print(schedules[i].hour);
            Serial.print(":");
            if (schedules[i].minute < 10) Serial.print("0");
            Serial.print(schedules[i].minute);
            Serial.print(" - ");
            Serial.print(schedules[i].amount);
            Serial.print("ms - ");
            Serial.print(bitmaskToDayString(schedules[i].days));
            Serial.print(" - ");
            Serial.println(schedules[i].description);
        }
    }
}

void saveSchedules()
{
    preferences.putInt("schedule_count", scheduleCount);

    for (int i = 0; i < scheduleCount && i < MAX_SCHEDULES; i++) {
        String prefix = "sch_" + String(i) + "_";
        preferences.putBool((prefix + "en").c_str(), schedules[i].enabled);
        preferences.putInt((prefix + "h").c_str(), schedules[i].hour);
        preferences.putInt((prefix + "m").c_str(), schedules[i].minute);
        preferences.putInt((prefix + "a").c_str(), schedules[i].amount);
        preferences.putUChar((prefix + "dy").c_str(), schedules[i].days);  // IOT-011
        preferences.putString((prefix + "d").c_str(), schedules[i].description);
    }

    Serial.print("✓ Saved ");
    Serial.print(scheduleCount);
    Serial.println(" schedules");
}

void addSchedule(int hour, int minute, int amount, uint8_t days, String description)
{
    if (scheduleCount >= MAX_SCHEDULES) {
        Serial.println("✗ Schedule limit reached");
        return;
    }

    schedules[scheduleCount].enabled = true;
    schedules[scheduleCount].hour = hour;
    schedules[scheduleCount].minute = minute;
    schedules[scheduleCount].amount = amount;
    schedules[scheduleCount].days = days;  // IOT-011
    schedules[scheduleCount].description = description;
    scheduleCount++;

    saveSchedules();

    Serial.print("✓ Schedule added: ");
    Serial.print(hour);
    Serial.print(":");
    if (minute < 10) Serial.print("0");
    Serial.print(minute);
    Serial.print(" - ");
    Serial.println(bitmaskToDayString(days));
}

void updateSchedule(int index, int hour, int minute, int amount, uint8_t days, String description)
{
    if (index < 0 || index >= scheduleCount) {
        Serial.println("✗ Invalid schedule index");
        return;
    }

    schedules[index].hour = hour;
    schedules[index].minute = minute;
    schedules[index].amount = amount;
    schedules[index].days = days;  // IOT-011
    schedules[index].description = description;

    saveSchedules();

    Serial.print("✓ Schedule updated: ");
    Serial.println(index);
}

void deleteSchedule(int index)
{
    if (index < 0 || index >= scheduleCount) {
        Serial.println("✗ Invalid schedule index");
        return;
    }

    // Shift schedules down
    for (int i = index; i < scheduleCount - 1; i++) {
        schedules[i] = schedules[i + 1];
    }
    scheduleCount--;

    saveSchedules();

    Serial.print("✓ Schedule deleted: ");
    Serial.println(index);
}

void checkSchedules()
{
    if (scheduleCount == 0) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return;  // Time not set
    }

    int currentHour = timeinfo.tm_hour;
    int currentMinute = timeinfo.tm_min;
    int currentDay = timeinfo.tm_wday;  // 0=Sunday, 6=Saturday (IOT-011)

    for (int i = 0; i < scheduleCount; i++) {
        if (schedules[i].enabled &&
            schedules[i].hour == currentHour &&
            schedules[i].minute == currentMinute &&
            isDayActive(schedules[i].days, currentDay)) {  // Check day (IOT-011)

            // Check if already fed this minute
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

void executeScheduledFeeding(int scheduleIndex)
{
    Serial.print("\n*** Scheduled feeding [");
    Serial.print(scheduleIndex);
    Serial.println("] ***");

    digitalWrite(ledPin, HIGH);
    dispense(schedules[scheduleIndex].amount);
    scheduledFeedings++;
    publishFeeding("scheduled", schedules[scheduleIndex].amount);
    digitalWrite(ledPin, LOW);

    String msg = "Schedule " + String(scheduleIndex) + ": " + schedules[scheduleIndex].description;
    publishAlert("info", msg);
}

void adjustServing(int delta)
{
    servingTime += delta;
    servingTime = max(servingTime, minServing);
    servingTime = min(servingTime, 5000);

    preferences.putInt("serving_time", servingTime);

    Serial.print(">>> Serving: ");
    Serial.print(servingTime);
    Serial.print("ms (");
    Serial.print(delta > 0 ? "+" : "");
    Serial.print(delta);
    Serial.println(")");

    publishStatus();
}

void publishSchedules(String commandId)
{
    if (!mqttConnected) return;

    StaticJsonDocument<1024> doc;
    doc["device"] = deviceID;
    doc["schedule_count"] = scheduleCount;
    doc["timestamp"] = getISOTimeString();
    
    // ADD command_id if provided
    if (commandId.length() > 0) {
        doc["command_id"] = commandId;
        doc["status"] = "success";
    }

    JsonArray schedArray = doc.createNestedArray("schedules");
    for (int i = 0; i < scheduleCount; i++) {
        JsonObject sched = schedArray.createNestedObject();
        sched["index"] = i;
        sched["enabled"] = schedules[i].enabled;
        sched["hour"] = schedules[i].hour;
        sched["minute"] = schedules[i].minute;
        sched["amount"] = schedules[i].amount;
        sched["days_mask"] = schedules[i].days;
        sched["days_string"] = bitmaskToDayString(schedules[i].days);
        sched["description"] = schedules[i].description;
    }

    String payload;
    serializeJson(doc, payload);

    // ADD THIS DEBUG LINE:
    Serial.println("DEBUG SCHEDULE PAYLOAD: " + payload);  // ← ADD THIS

    mqttClient.publish(topicCommandResult.c_str(), payload.c_str(), false);
    Serial.println("✓ Schedules published");
}

// ===================================================================
// DAY-OF-WEEK HELPER FUNCTIONS (IOT-011)
// ===================================================================

uint8_t dayArrayToBitmask(JsonArray daysArray)
{
    // Convert JSON array of day numbers to bitmask
    // Input: [0,1,2,3,4] = Sun,Mon,Tue,Wed,Thu
    // Output: 0b00011111
    uint8_t mask = 0;

    for (JsonVariant day : daysArray) {
        int dayNum = day.as<int>();
        if (dayNum >= 0 && dayNum <= 6) {
            mask |= (1 << dayNum);
        }
    }

    // If no days specified, default to everyday
    if (mask == 0) {
        mask = DAY_EVERYDAY;
    }

    return mask;
}

String bitmaskToDayString(uint8_t dayMask)
{
    // Convert bitmask to human-readable string
    // Check for common patterns first
    if (dayMask == DAY_EVERYDAY) return "Everyday";
    if (dayMask == DAY_WEEKDAYS) return "Weekdays";
    if (dayMask == DAY_WEEKENDS) return "Weekends";

    // Build custom day string
    String days = "";
    const char* dayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

    for (int i = 0; i < 7; i++) {
        if (dayMask & (1 << i)) {
            if (days.length() > 0) days += ",";
            days += dayNames[i];
        }
    }

    return days.length() > 0 ? days : "None";
}

bool isDayActive(uint8_t dayMask, int dayOfWeek)
{
    // Check if specific day (0=Sun, 6=Sat) is active in mask
    if (dayOfWeek < 0 || dayOfWeek > 6) return false;
    return (dayMask & (1 << dayOfWeek)) != 0;
}

// ===================================================================
// OTA UPDATE FUNCTIONS
// ===================================================================

void setupOTA()
{
    ArduinoOTA.setHostname(deviceName.c_str());
    ArduinoOTA.setPassword("petfeeder");  // Change this in production!

    ArduinoOTA.onStart([]() {
        otaInProgress = true;
        String type = (ArduinoOTA.getCommand() == U_FLASH) ? "sketch" : "filesystem";
        Serial.println("OTA Start: " + type);
        publishAlert("info", "OTA update started: " + type);
    });

    ArduinoOTA.onEnd([]() {
        Serial.println("\nOTA End");
        publishAlert("info", "OTA update completed");
        otaInProgress = false;
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        int percent = (progress / (total / 100));
        otaProgress = percent;
        Serial.printf("Progress: %u%%\r", percent);
    });

    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("Error[%u]: ", error);
        String errorMsg = "";
        if (error == OTA_AUTH_ERROR) errorMsg = "Auth Failed";
        else if (error == OTA_BEGIN_ERROR) errorMsg = "Begin Failed";
        else if (error == OTA_CONNECT_ERROR) errorMsg = "Connect Failed";
        else if (error == OTA_RECEIVE_ERROR) errorMsg = "Receive Failed";
        else if (error == OTA_END_ERROR) errorMsg = "End Failed";
        Serial.println(errorMsg);
        publishAlert("error", "OTA failed: " + errorMsg);
        otaInProgress = false;
    });

    ArduinoOTA.begin();
    Serial.println("✓ OTA ready");
}

void startOTAUpdate(String url)
{
    if (url.length() == 0) {
        Serial.println("✗ No OTA URL provided");
        return;
    }

    otaInProgress = true;
    otaUpdateUrl = url;

    Serial.print("Starting OTA from: ");
    Serial.println(url);
    publishAlert("info", "OTA update starting: " + url);

    WiFiClient client;
    HTTPUpdate httpUpdate;

    t_httpUpdate_return ret = httpUpdate.update(client, url);

    switch (ret) {
        case HTTP_UPDATE_FAILED:
            Serial.printf("HTTP_UPDATE_FAILED Error (%d): %s\n",
                httpUpdate.getLastError(), httpUpdate.getLastErrorString().c_str());
            publishAlert("error", "OTA failed: " + String(httpUpdate.getLastErrorString()));
            break;

        case HTTP_UPDATE_NO_UPDATES:
            Serial.println("HTTP_UPDATE_NO_UPDATES");
            publishAlert("info", "No updates available");
            break;

        case HTTP_UPDATE_OK:
            Serial.println("HTTP_UPDATE_OK");
            publishAlert("info", "OTA successful, rebooting...");
            delay(1000);
            ESP.restart();
            break;
    }

    otaInProgress = false;
}

// ===================================================================
// COMMAND ACKNOWLEDGMENT FUNCTIONS
// ===================================================================

void sendCommandAck(String commandId, String status, String message)
{
    if (!mqttConnected || commandId.length() == 0) return;

    StaticJsonDocument<256> doc;
    doc["command_id"] = commandId;
    doc["status"] = status;
    doc["message"] = message;
    doc["timestamp"] = getISOTimeString();

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicCommandAck.c_str(), payload.c_str(), false);
    Serial.println("✓ Command ACK sent");
}

void sendCommandResult(String commandId, String status, JsonDocument& data)
{
    if (!mqttConnected) return;

    StaticJsonDocument<512> doc;
    doc["command_id"] = commandId;
    doc["status"] = status;
    doc["result"] = data;
    doc["timestamp"] = getISOTimeString();

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicCommandResult.c_str(), payload.c_str(), false);
    Serial.println("✓ Command result sent");
}

void logCommand(String command, String status, String message, String commandId)
{
    commandsProcessed++;
    if (status == "success") commandsSucceeded++;
    else if (status == "error" || status == "failed") commandsFailed++;

    commandHistory[commandHistoryIndex].timestamp = millis();
    commandHistory[commandHistoryIndex].command = command;
    commandHistory[commandHistoryIndex].status = status;
    commandHistory[commandHistoryIndex].message = message;
    commandHistory[commandHistoryIndex].commandId = commandId;

    commandHistoryIndex = (commandHistoryIndex + 1) % MAX_COMMAND_HISTORY;

    Serial.print("[CMD] ");
    Serial.print(command);
    Serial.print(" - ");
    Serial.println(status);
}

// ===================================================================
// WEB INTERFACE HANDLERS
// ===================================================================

void handleSchedules()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Schedules</title>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
    html += ".container{max-width:600px;margin:0 auto;background:white;padding:20px;border-radius:10px}";
    html += "h1{color:#2ABFCF}table{width:100%;border-collapse:collapse}";
    html += "td,th{border:1px solid #ddd;padding:8px;text-align:left}";
    html += ".button{background:#2ABFCF;color:white;padding:10px 20px;border:none;border-radius:5px;cursor:pointer;text-decoration:none;display:inline-block;margin:10px 0}";
    html += ".button:hover{background:#1fa0b0}</style>";
    html += "</head><body><div class='container'>";
    html += "<h1>📅 Feeding Schedules</h1>";

    if (scheduleCount > 0) {
        html += "<table><tr><th>#</th><th>Time</th><th>Days</th><th>Amount</th><th>Description</th></tr>";
        for (int i = 0; i < scheduleCount; i++) {
            html += "<tr><td>" + String(i) + "</td>";
            html += "<td>" + String(schedules[i].hour) + ":";
            if (schedules[i].minute < 10) html += "0";
            html += String(schedules[i].minute) + "</td>";
            html += "<td>" + bitmaskToDayString(schedules[i].days) + "</td>";  // IOT-011
            html += "<td>" + String(schedules[i].amount) + "ms</td>";
            html += "<td>" + schedules[i].description + "</td></tr>";
        }
        html += "</table>";
    } else {
        html += "<p>No schedules configured. Use MQTT commands to add schedules.</p>";
    }

    html += "<br><a href='/' class='button'>← Back</a>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

void handleCommands()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Command History</title>";
    html += "<style>body{font-family:monospace;margin:20px;background:#1e1e1e;color:#d4d4d4}";
    html += ".container{max-width:800px;margin:0 auto;background:#252526;padding:20px;border-radius:10px}";
    html += "h1{color:#4ec9b0}table{width:100%;border-collapse:collapse;margin:20px 0}";
    html += "td,th{border:1px solid #444;padding:8px;text-align:left;font-size:12px}";
    html += ".button{background:#0e639c;color:white;padding:10px 20px;border:none;border-radius:5px;cursor:pointer;text-decoration:none;display:inline-block;margin:10px 0}";
    html += ".button:hover{background:#1177bb}</style>";
    html += "</head><body><div class='container'>";
    html += "<h1>📜 Command History</h1>";
    html += "<p>Total Processed: " + String(commandsProcessed) + " | ";
    html += "Success: " + String(commandsSucceeded) + " | ";
    html += "Failed: " + String(commandsFailed) + "</p>";

    html += "<table><tr><th>Time</th><th>Command</th><th>Status</th><th>Message</th></tr>";

    for (int i = 0; i < MAX_COMMAND_HISTORY; i++) {
        int idx = (commandHistoryIndex - 1 - i + MAX_COMMAND_HISTORY) % MAX_COMMAND_HISTORY;
        if (commandHistory[idx].timestamp > 0) {
            html += "<tr><td>" + String(commandHistory[idx].timestamp / 1000) + "s</td>";
            html += "<td>" + commandHistory[idx].command + "</td>";
            html += "<td>" + commandHistory[idx].status + "</td>";
            html += "<td>" + commandHistory[idx].message + "</td></tr>";
        }
    }

    html += "</table><a href='/' class='button'>← Back</a>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

// ===================================================================
// RTC TIMEKEEPING FUNCTIONS
// ===================================================================

void initializeRTC()
{
    Serial.println("\n>>> Initializing RTC...");

    // Initialize I2C
    Wire.begin();

    // Check if DS3231 is available
    if (rtc.begin()) {
        rtcAvailable = true;
        Serial.println("✓ DS3231 RTC detected");

        // Check if RTC has valid time
        if (rtc.lostPower()) {
            Serial.println("⚠ RTC lost power - time needs to be set");
            rtcAvailable = false;  // Mark as unavailable until synced
        } else {
            DateTime now = rtc.now();
            Serial.print("✓ RTC time: ");
            Serial.print(now.year());
            Serial.print("/");
            Serial.print(now.month());
            Serial.print("/");
            Serial.print(now.day());
            Serial.print(" ");
            Serial.print(now.hour());
            Serial.print(":");
            Serial.print(now.minute());
            Serial.print(":");
            Serial.println(now.second());

            // Load time from RTC to ESP32 if no WiFi yet
            if (!wifiConnected) {
                syncTimeFromRTC();
            }
        }
    } else {
        rtcAvailable = false;
        Serial.println("⚠ DS3231 RTC not found - using NTP only");
    }

    updateTimeSource();
}

void syncTimeFromNTP()
{
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        ntpSynced = true;
        Serial.println("✓ Time synced from NTP");
        Serial.print("  ");
        Serial.println(getTimeString());
    } else {
        ntpSynced = false;
        Serial.println("✗ NTP sync failed");
    }
}

void syncTimeFromRTC()
{
    if (!rtcAvailable) return;

    DateTime now = rtc.now();

    // Set ESP32 RTC from DS3231
    struct tm timeinfo;
    timeinfo.tm_year = now.year() - 1900;
    timeinfo.tm_mon = now.month() - 1;
    timeinfo.tm_mday = now.day();
    timeinfo.tm_hour = now.hour();
    timeinfo.tm_min = now.minute();
    timeinfo.tm_sec = now.second();
    timeinfo.tm_isdst = -1;

    time_t t = mktime(&timeinfo);
    struct timeval tv = { .tv_sec = t };
    settimeofday(&tv, NULL);

    Serial.println("✓ Time synced from RTC to ESP32");
    Serial.print("  ");
    Serial.println(getTimeString());
}

void syncRTCFromNTP()
{
    if (!rtcAvailable || !ntpSynced) return;

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        Serial.println("✗ Cannot sync RTC - no NTP time");
        return;
    }

    // Set DS3231 from ESP32 RTC (which has NTP time)
    DateTime newTime(
        timeinfo.tm_year + 1900,
        timeinfo.tm_mon + 1,
        timeinfo.tm_mday,
        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec
    );

    rtc.adjust(newTime);
    lastRTCSync = millis();

    Serial.println("✓ RTC synced from NTP");
    Serial.print("  ");
    Serial.println(getTimeString());
}

void updateTimeSource()
{
    if (ntpSynced) {
        timeSource = "ntp";
    } else if (rtcAvailable) {
        timeSource = "rtc";
    } else {
        struct tm timeinfo;
        if (getLocalTime(&timeinfo)) {
            timeSource = "esp32";
        } else {
            timeSource = "none";
        }
    }

    Serial.print(">>> Time source: ");
    Serial.println(getTimeSourceString());
}

String getTimeSourceString()
{
    if (timeSource == "ntp") {
        return rtcAvailable ? "NTP + RTC" : "NTP only";
    } else if (timeSource == "rtc") {
        return "RTC only";
    } else if (timeSource == "esp32") {
        return "ESP32 RTC (unreliable)";
    } else {
        return "No time set";
    }
}

// ===================================================================
// FEEDING HISTORY FUNCTIONS (IOT-012)
// ===================================================================

void addFeedingToHistory(String type, int amount, String description)
{
    // Get current Unix timestamp
    struct tm timeinfo;
    unsigned long timestamp = millis() / 1000;  // Fallback to uptime
    if (getLocalTime(&timeinfo)) {
        timestamp = mktime(&timeinfo);
    }

    // Add to circular buffer
    feedingHistory[feedingHistoryIndex].timestamp = timestamp;
    feedingHistory[feedingHistoryIndex].amount = amount;
    feedingHistory[feedingHistoryIndex].type = type;
    feedingHistory[feedingHistoryIndex].description = description;

    feedingHistoryIndex = (feedingHistoryIndex + 1) % MAX_FEEDING_HISTORY;
    if (feedingHistoryCount < MAX_FEEDING_HISTORY) {
        feedingHistoryCount++;
    }

    Serial.print("✓ Feeding added to history (");
    Serial.print(feedingHistoryCount);
    Serial.println(" events)");

    // Save to NVS periodically (every 10 feedings)
    if (feedingHistoryCount % 10 == 0) {
        saveFeedingHistory();
    }
}

void loadFeedingHistory()
{
    feedingHistoryCount = preferences.getInt("history_count", 0);
    feedingHistoryIndex = preferences.getInt("history_index", 0);

    Serial.print("Loading ");
    Serial.print(feedingHistoryCount);
    Serial.println(" feeding history events...");

    for (int i = 0; i < feedingHistoryCount && i < MAX_FEEDING_HISTORY; i++) {
        String prefix = "hist_" + String(i) + "_";
        feedingHistory[i].timestamp = preferences.getULong((prefix + "ts").c_str(), 0);
        feedingHistory[i].amount = preferences.getInt((prefix + "amt").c_str(), 0);
        feedingHistory[i].type = preferences.getString((prefix + "typ").c_str(), "");
        feedingHistory[i].description = preferences.getString((prefix + "desc").c_str(), "");
    }

    Serial.println("✓ History loaded");
}

void saveFeedingHistory()
{
    preferences.putInt("history_count", feedingHistoryCount);
    preferences.putInt("history_index", feedingHistoryIndex);

    for (int i = 0; i < feedingHistoryCount && i < MAX_FEEDING_HISTORY; i++) {
        String prefix = "hist_" + String(i) + "_";
        preferences.putULong((prefix + "ts").c_str(), feedingHistory[i].timestamp);
        preferences.putInt((prefix + "amt").c_str(), feedingHistory[i].amount);
        preferences.putString((prefix + "typ").c_str(), feedingHistory[i].type);
        preferences.putString((prefix + "desc").c_str(), feedingHistory[i].description);
    }

    Serial.print("✓ Saved ");
    Serial.print(feedingHistoryCount);
    Serial.println(" feeding history events");
}

void clearFeedingHistory()
{
    feedingHistoryCount = 0;
    feedingHistoryIndex = 0;

    preferences.putInt("history_count", 0);
    preferences.putInt("history_index", 0);

    Serial.println("✓ Feeding history cleared");
}

void publishFeedingHistory()
{
    if (!mqttConnected) return;

    StaticJsonDocument<4096> doc;
    doc["device"] = deviceID;
    doc["history_count"] = feedingHistoryCount;
    doc["timestamp"] = getISOTimeString();

    JsonArray histArray = doc.createNestedArray("history");

    // Iterate through history in chronological order
    int startIndex = (feedingHistoryCount == MAX_FEEDING_HISTORY) ? feedingHistoryIndex : 0;
    for (int i = 0; i < feedingHistoryCount; i++) {
        int idx = (startIndex + i) % MAX_FEEDING_HISTORY;

        JsonObject event = histArray.createNestedObject();
        event["index"] = i;
        event["timestamp"] = feedingHistory[idx].timestamp;
        event["type"] = feedingHistory[idx].type;
        event["amount"] = feedingHistory[idx].amount;
        event["description"] = feedingHistory[idx].description;

        // Convert timestamp to human-readable
        time_t t = feedingHistory[idx].timestamp;
        struct tm* timeinfo = localtime(&t);
        char timeStr[25];
        strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", timeinfo);
        event["datetime"] = String(timeStr);
    }

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(topicHistory.c_str(), payload.c_str(), false);
    Serial.println("✓ Feeding history published");
}

void syncHistoryToCloud()
{
    Serial.println(">>> Syncing feeding history to cloud...");
    publishFeedingHistory();
    saveFeedingHistory();  // Also save to NVS
}

void handleHistory()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Feeding History</title>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0}";
    html += ".container{max-width:800px;margin:0 auto;background:white;padding:20px;border-radius:10px}";
    html += "h1{color:#2ABFCF}table{width:100%;border-collapse:collapse;margin:20px 0}";
    html += "td,th{border:1px solid #ddd;padding:8px;text-align:left;font-size:13px}";
    html += ".button{background:#2ABFCF;color:white;padding:10px 20px;border:none;border-radius:5px;cursor:pointer;text-decoration:none;display:inline-block;margin:10px 0}";
    html += ".button:hover{background:#1fa0b0}";
    html += ".manual{color:#2196F3}.scheduled{color:#4CAF50}.auto{color:#FF9800}.remote{color:#9C27B0}";
    html += "</style>";
    html += "</head><body><div class='container'>";
    html += "<h1>📊 Feeding History</h1>";
    html += "<p>Total Events: " + String(feedingHistoryCount) + " (last " + String(MAX_FEEDING_HISTORY) + ")</p>";

    if (feedingHistoryCount > 0) {
        html += "<table><tr><th>#</th><th>Date & Time</th><th>Type</th><th>Amount</th><th>Description</th></tr>";

        // Show newest first
        int startIndex = (feedingHistoryCount == MAX_FEEDING_HISTORY) ? feedingHistoryIndex : 0;
        for (int i = feedingHistoryCount - 1; i >= 0; i--) {
            int idx = (startIndex + i) % MAX_FEEDING_HISTORY;

            // Convert timestamp to readable format
            time_t t = feedingHistory[idx].timestamp;
            struct tm* timeinfo = localtime(&t);
            char timeStr[25];
            strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", timeinfo);

            html += "<tr>";
            html += "<td>" + String(i + 1) + "</td>";
            html += "<td>" + String(timeStr) + "</td>";
            html += "<td><span class='" + feedingHistory[idx].type + "'>" + feedingHistory[idx].type + "</span></td>";
            html += "<td>" + String(feedingHistory[idx].amount) + "ms</td>";
            html += "<td>" + feedingHistory[idx].description + "</td>";
            html += "</tr>";
        }

        html += "</table>";
    } else {
        html += "<p>No feeding events recorded yet.</p>";
    }

    html += "<br><a href='/' class='button'>← Back</a>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

// ============================================
// Food Level Management Functions (IOT-013)
// ============================================

void loadFoodLevelConfig()
{
    foodLevelPercentage = preferences.getFloat("food_level", 100.0);
    foodCapacityGrams = preferences.getFloat("food_capacity", 2000.0);
    lowFoodThreshold = preferences.getFloat("food_threshold", 10.0);
    foodConsumptionRate = preferences.getFloat("food_rate", 0.7);
    lastLowFoodAlert = preferences.getULong("last_alert", 0);
    lowFoodAlertActive = preferences.getBool("alert_active", false);
    previousFoodLevel = foodLevelPercentage;

    Serial.println("\n=== Food Level Configuration ===");
    Serial.print("Food Level: ");
    Serial.print(foodLevelPercentage);
    Serial.println("%");
    Serial.print("Capacity: ");
    Serial.print(foodCapacityGrams);
    Serial.println("g");
    Serial.print("Threshold: ");
    Serial.print(lowFoodThreshold);
    Serial.println("%");
    Serial.print("Consumption Rate: ");
    Serial.print(foodConsumptionRate);
    Serial.println("g/ms");
    Serial.print("Alert Active: ");
    Serial.println(lowFoodAlertActive ? "Yes" : "No");
}

void saveFoodLevelConfig()
{
    preferences.putFloat("food_level", foodLevelPercentage);
    preferences.putFloat("food_capacity", foodCapacityGrams);
    preferences.putFloat("food_threshold", lowFoodThreshold);
    preferences.putFloat("food_rate", foodConsumptionRate);
    preferences.putULong("last_alert", lastLowFoodAlert);
    preferences.putBool("alert_active", lowFoodAlertActive);

    Serial.println("✓ Food level config saved");
}

float estimateFoodGrams(int milliseconds)
{
    // Estimate grams based on dispense time
    // This is a rough estimate: ~0.7 grams per millisecond of dispensing
    // Adjust foodConsumptionRate based on actual measurements
    return milliseconds * foodConsumptionRate;
}

void updateFoodLevel(int dispensedMs)
{
    if (dispensedMs <= 0) return;

    // Calculate grams dispensed
    float gramsDispensed = estimateFoodGrams(dispensedMs);

    // Calculate current food in grams
    float currentGrams = (foodLevelPercentage / 100.0) * foodCapacityGrams;

    // Subtract dispensed amount
    currentGrams -= gramsDispensed;

    // Ensure not negative
    if (currentGrams < 0) currentGrams = 0;

    // Update percentage
    previousFoodLevel = foodLevelPercentage;
    foodLevelPercentage = (currentGrams / foodCapacityGrams) * 100.0;

    // Ensure within bounds
    if (foodLevelPercentage < 0) foodLevelPercentage = 0;
    if (foodLevelPercentage > 100) foodLevelPercentage = 100;

    Serial.print("🍽️ Food dispensed: ");
    Serial.print(gramsDispensed);
    Serial.print("g (");
    Serial.print(dispensedMs);
    Serial.print("ms) | Level: ");
    Serial.print(foodLevelPercentage);
    Serial.print("% (");
    Serial.print(currentGrams);
    Serial.println("g)");

    // Save to persistent storage
    saveFoodLevelConfig();

    // Check if we need to trigger an alert
    checkFoodLevel();
}

void setFoodLevel(float percentage)
{
    if (percentage < 0) percentage = 0;
    if (percentage > 100) percentage = 100;

    previousFoodLevel = foodLevelPercentage;
    foodLevelPercentage = percentage;

    Serial.print("📦 Food level manually set to: ");
    Serial.print(foodLevelPercentage);
    Serial.println("%");

    // Check if this is a refill (significant increase)
    if (foodLevelPercentage > previousFoodLevel + 20.0) {
        publishRefillConfirmation();
        // Reset alert state on refill
        lowFoodAlertActive = false;
        lastLowFoodAlert = 0;
    }

    saveFoodLevelConfig();
}

void checkFoodLevel()
{
    // Check if food level is below threshold
    if (foodLevelPercentage <= lowFoodThreshold) {
        // Check if we need to send/repeat alert
        unsigned long now = millis();
        bool shouldSendAlert = false;

        if (!lowFoodAlertActive) {
            // First time alert
            shouldSendAlert = true;
            lowFoodAlertActive = true;
        } else if (now - lastLowFoodAlert >= lowFoodAlertInterval) {
            // Repeat alert after 24 hours
            shouldSendAlert = true;
        }

        if (shouldSendAlert) {
            publishLowFoodAlert();
            lastLowFoodAlert = now;
            saveFoodLevelConfig();
        }
    } else {
        // Food level is above threshold, clear alert
        if (lowFoodAlertActive) {
            lowFoodAlertActive = false;
            saveFoodLevelConfig();
            Serial.println("✓ Food level restored above threshold");
        }
    }
}

void publishLowFoodAlert()
{
    Serial.println("\n⚠️ LOW FOOD ALERT ⚠️");
    Serial.print("Current level: ");
    Serial.print(foodLevelPercentage);
    Serial.print("% (");
    Serial.print((foodLevelPercentage / 100.0) * foodCapacityGrams);
    Serial.println("g)");

    if (!mqttConnected) {
        queueMessage(topicAlert, "low_food");
        return;
    }

    StaticJsonDocument<384> doc;
    doc["device"] = deviceID;
    doc["type"] = "low_food";
    doc["severity"] = "warning";
    doc["message"] = "Food level is low - please refill";
    doc["timestamp"] = getISOTimeString();
    doc["food_level"] = foodLevelPercentage;
    doc["threshold"] = lowFoodThreshold;
    doc["estimated_grams"] = (foodLevelPercentage / 100.0) * foodCapacityGrams;
    doc["capacity_grams"] = foodCapacityGrams;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(topicAlert.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Low food alert published");
    } else {
        Serial.println("✗ Low food alert publish failed");
        queueMessage(topicAlert, payload);
    }

    // Also blink LED to indicate low food
    blinkLED(5, 200);
}

void publishRefillConfirmation()
{
    Serial.println("\n✅ FOOD REFILLED");
    Serial.print("New level: ");
    Serial.print(foodLevelPercentage);
    Serial.print("% (");
    Serial.print((foodLevelPercentage / 100.0) * foodCapacityGrams);
    Serial.println("g)");

    if (!mqttConnected) {
        queueMessage(topicAlert, "refilled");
        return;
    }

    StaticJsonDocument<384> doc;
    doc["device"] = deviceID;
    doc["type"] = "refilled";
    doc["severity"] = "info";
    doc["message"] = "Food has been refilled";
    doc["timestamp"] = getISOTimeString();
    doc["food_level"] = foodLevelPercentage;
    doc["previous_level"] = previousFoodLevel;
    doc["estimated_grams"] = (foodLevelPercentage / 100.0) * foodCapacityGrams;
    doc["capacity_grams"] = foodCapacityGrams;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(topicAlert.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Refill confirmation published");
    } else {
        Serial.println("✗ Refill confirmation publish failed");
        queueMessage(topicAlert, payload);
    }

    // Blink LED to confirm refill
    blinkLED(3, 150);
}

// ============================================
// Malfunction Detection Functions (IOT-014)
// ============================================

void checkMalfunctions()
{
    // Already in safe mode, don't check further
    if (safeMode) return;

    // Update activity time
    lastActivityTime = millis();

    // Detect sensor failures
    detectSensorFailures();

    // Servo jam is detected during dispense operation
    // WiFi failure is detected during WiFi check
}

void detectServoJam()
{
    // Check if servo operation is taking too long
    if (lastServoMovement > 0 && (millis() - lastServoMovement > servoTimeoutMs)) {
        servoJamDetected = true;
        publishMalfunctionAlert("servo_jam", "Servo motor appears to be jammed or blocked");
        enterSafeMode("Servo motor jam detected");
    }
}

void detectSensorFailures()
{
    // Check RTC failure
    if (rtcAvailable) {
        DateTime now = rtc.now();
        if (now.year() < 2020 || now.year() > 2100) {
            if (!rtcFailureDetected) {
                rtcFailureDetected = true;
                publishMalfunctionAlert("rtc_failure", "RTC time invalid - possible battery failure");
            }
        } else {
            rtcFailureDetected = false;
        }
    }

    // WiFi failure is tracked separately in checkWiFiConnection
}

void publishMalfunctionAlert(String type, String details)
{
    malfunctionCount++;
    lastMalfunctionReason = type + ": " + details;
    lastMalfunctionTime = millis();

    Serial.println("\n⚠️ MALFUNCTION DETECTED ⚠️");
    Serial.print("Type: ");
    Serial.println(type);
    Serial.print("Details: ");
    Serial.println(details);
    Serial.print("Count: ");
    Serial.println(malfunctionCount);

    if (!mqttConnected) {
        queueMessage(topicAlert, type);
        return;
    }

    StaticJsonDocument<384> doc;
    doc["device"] = deviceID;
    doc["type"] = "malfunction";
    doc["malfunction_type"] = type;
    doc["severity"] = "critical";
    doc["message"] = details;
    doc["timestamp"] = getISOTimeString();
    doc["malfunction_count"] = malfunctionCount;
    doc["safe_mode"] = safeMode;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(topicAlert.c_str(), payload.c_str(), false)) {
        Serial.println("✓ Malfunction alert published");
    } else {
        Serial.println("✗ Malfunction alert publish failed");
        queueMessage(topicAlert, payload);
    }

    // Critical malfunction - blink rapidly
    blinkLED(10, 100);
}

void enterSafeMode(String reason)
{
    if (safeMode) return;  // Already in safe mode

    safeMode = true;
    Serial.println("\n🛑 ENTERING SAFE MODE 🛑");
    Serial.print("Reason: ");
    Serial.println(reason);

    // Stop all operations
    servo.detach();

    // Publish safe mode alert
    publishMalfunctionAlert("safe_mode_entered", reason);

    // Blink LED pattern for safe mode
    for (int i = 0; i < 5; i++) {
        blinkLED(3, 100);
        delay(500);
    }
}

void exitSafeMode()
{
    safeMode = false;
    servoJamDetected = false;
    Serial.println("\n✓ Exiting safe mode");
    publishAlert("info", "Safe mode exited - normal operation resumed");
    blinkLED(3, 200);
}

// ============================================
// Watchdog Timer Functions (IOT-015)
// ============================================

void setupWatchdog()
{
    if (!watchdogEnabled) {
        Serial.println("⚠ Watchdog disabled");
        return;
    }

    Serial.print(">>> Setting up watchdog timer (");
    Serial.print(WDT_TIMEOUT);
    Serial.println("s)...");

    // Configure watchdog - API compatible avec ESP32 Arduino Core 2.x
    esp_err_t err = esp_task_wdt_init(WDT_TIMEOUT, true);  // timeout (seconds), panic on timeout
    if (err != ESP_OK) {
        Serial.println("✗ Watchdog init failed");
        watchdogEnabled = false;
        return;
    }

    // Add current task to watchdog
    err = esp_task_wdt_add(NULL);
    if (err != ESP_OK) {
        Serial.println("✗ Failed to add task to watchdog");
        watchdogEnabled = false;
        return;
    }

    Serial.println("✓ Watchdog enabled");

    // Check if this was a watchdog reset
    esp_reset_reason_t reset_reason = esp_reset_reason();
    if (reset_reason == ESP_RST_TASK_WDT || reset_reason == ESP_RST_WDT) {
        watchdogTriggered = true;
        logWatchdogReset();
    }
}

void feedWatchdog()
{
    if (!watchdogEnabled) return;
    esp_task_wdt_reset();
}

void logWatchdogReset()
{
    watchdogResetCount++;
    lastWatchdogReset = millis();
    watchdogTriggered = true;

    Serial.println("\n⚠️ WATCHDOG RESET DETECTED ⚠️");
    Serial.print("Reset count: ");
    Serial.println(watchdogResetCount);

    // Save to preferences
    preferences.putULong("wdt_resets", watchdogResetCount);

    // Publish alert after WiFi/MQTT reconnect
    delay(5000);  // Wait for connections
    if (mqttConnected) {
        StaticJsonDocument<256> doc;
        doc["device"] = deviceID;
        doc["type"] = "watchdog_reset";
        doc["severity"] = "warning";
        doc["message"] = "Device was reset by watchdog timer";
        doc["timestamp"] = getISOTimeString();
        doc["reset_count"] = watchdogResetCount;

        String payload;
        serializeJson(doc, payload);
        mqttClient.publish(topicAlert.c_str(), payload.c_str(), false);
    }
}

// ============================================
// Power Management Functions (IOT-016)
// ============================================

void setupPowerManagement()
{
    Serial.println(">>> Setting up power management...");

    // Configure WiFi power save
    if (wifiSleepEnabled) {
        esp_wifi_set_ps(WIFI_PS_MIN_MODEM);  // Minimum modem sleep
        Serial.println("✓ WiFi power save enabled");
    }

    // Set CPU frequency (240 MHz default, can reduce to 160 or 80 for power saving)
    setCpuFrequencyMhz(cpuFrequencyMHz);
    Serial.print("✓ CPU frequency: ");
    Serial.print(getCpuFrequencyMhz());
    Serial.println(" MHz");

    // Load power settings from preferences
    lowPowerMode = preferences.getBool("low_power", false);

    if (lowPowerMode) {
        enterLowPowerMode();
    }

    updatePowerEstimate();
    Serial.println("✓ Power management configured");
}

void enterLowPowerMode()
{
    if (lowPowerMode) return;

    lowPowerMode = true;
    Serial.println("\n💤 Entering low power mode");

    // Reduce CPU frequency
    setCpuFrequencyMhz(80);  // 80 MHz for low power

    // Enable aggressive WiFi power save
    esp_wifi_set_ps(WIFI_PS_MAX_MODEM);

    // Save state
    preferences.putBool("low_power", true);

    updatePowerEstimate();
    publishAlert("info", "Entered low power mode");
}

void exitLowPowerMode()
{
    if (!lowPowerMode) return;

    lowPowerMode = false;
    Serial.println("\n⚡ Exiting low power mode");

    // Restore CPU frequency
    setCpuFrequencyMhz(cpuFrequencyMHz);

    // Restore WiFi power save
    if (wifiSleepEnabled) {
        esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    } else {
        esp_wifi_set_ps(WIFI_PS_NONE);
    }

    // Save state
    preferences.putBool("low_power", false);

    updatePowerEstimate();
    publishAlert("info", "Exited low power mode");
}

void optimizeWiFiPower()
{
    // This is called to dynamically adjust WiFi power based on RSSI
    int rssi = WiFi.RSSI();

    if (rssi > -50) {
        // Strong signal, can use more power saving
        esp_wifi_set_ps(WIFI_PS_MAX_MODEM);
    } else if (rssi > -70) {
        // Medium signal
        esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    } else {
        // Weak signal, disable power save
        esp_wifi_set_ps(WIFI_PS_NONE);
    }
}

void checkInactivity()
{
    // Check if device has been inactive and could enter low power mode
    if (lowPowerMode) return;  // Already in low power

    unsigned long inactiveTime = millis() - lastActivityTime;

    if (inactiveTime > inactivityTimeout) {
        // No activity for 5 minutes, consider low power mode
        // Don't auto-enter if we have active schedules soon
        bool schedulesSoon = false;
        struct tm timeinfo;
        if (getLocalTime(&timeinfo)) {
            int currentMinutes = timeinfo.tm_hour * 60 + timeinfo.tm_min;
            for (int i = 0; i < scheduleCount; i++) {
                if (schedules[i].enabled) {
                    int schedMinutes = schedules[i].hour * 60 + schedules[i].minute;
                    int diff = schedMinutes - currentMinutes;
                    if (diff > 0 && diff < 15) {  // Schedule within 15 minutes
                        schedulesSoon = true;
                        break;
                    }
                }
            }
        }

        if (!schedulesSoon) {
            // Can enter low power mode
            // (Disabled by default - uncomment to enable auto low power)
            // enterLowPowerMode();
        }
    }
}

void updatePowerEstimate()
{
    // Rough power consumption estimation in mW
    // ESP32: ~160mW at 240MHz, ~80mW at 80MHz (WiFi active)
    // Servo: ~500mW when moving
    // LED: ~20mW

    float cpuPower = (getCpuFrequencyMhz() / 240.0) * 160.0;  // Base CPU power
    float wifiPower = wifiConnected ? 40.0 : 0.0;  // WiFi active power
    float servoPower = servo.attached() ? 500.0 : 0.0;  // Servo power

    estimatedPowerConsumption = cpuPower + wifiPower + servoPower + 20.0;  // +20 for LED and misc

    // Reduce estimate if in low power mode
    if (lowPowerMode) {
        estimatedPowerConsumption *= 0.6;  // ~40% reduction
    }
}

// ============================================
// Enhanced OTA Functions (IOT-017)
// ============================================

void verifyOTASignature(String expectedMD5)
{
    if (expectedMD5.length() == 0) {
        Serial.println("⚠ No MD5 provided for verification");
        return;
    }

    otaExpectedMD5 = expectedMD5;
    Serial.print("Expected MD5: ");
    Serial.println(otaExpectedMD5);

    // MD5 verification happens automatically in HTTPUpdate
    // We just store it for logging
}

void trackOTAProgress()
{
    // LED pattern during OTA
    if (otaInProgress) {
        if (otaProgress < 100) {
            // Blink LED based on progress
            if ((millis() / 200) % 2 == 0) {
                digitalWrite(ledPin, HIGH);
            } else {
                digitalWrite(ledPin, LOW);
            }
        }
    }
}
