/*
 * PetFeeder - Arduino Nano ESP32 with BLE WiFi Provisioning
 *
 * Hardware: Arduino Nano ESP32
 * Features:
 * - Servo-based food dispensing
 * - BLE-based WiFi configuration (no hardcoded credentials!)
 * - WiFi connectivity with auto-reconnection
 * - Web interface for monitoring
 * - NTP time synchronization
 * - Persistent credential storage
 *
 * Pin Connections:
 * - Servo Motor: D9 (GPIO9)
 * - Dispense Button: D5 (GPIO5) - with internal pull-up
 * - Plus Button: D7 (GPIO7) - with internal pull-up (hold 5s for factory reset)
 * - Minus Button: D6 (GPIO6) - with internal pull-up
 * - Status LED: D13 (built-in LED)
 *
 * BLE Setup Process:
 * 1. On first boot, device enters BLE configuration mode
 * 2. Connect using "nRF Connect" or similar BLE app
 * 3. Device name: "PetFeeder-XXXXXX"
 * 4. Send WiFi credentials via BLE characteristics
 * 5. Device connects to WiFi and starts web server
 * 6. BLE automatically disables after successful WiFi connection
 *
 * Factory Reset:
 * - Hold Plus button (D7) for 5 seconds during startup
 * - Clears stored WiFi credentials
 * - Returns to BLE configuration mode
 */

#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>
#include <time.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "config.h"  // WiFi credentials and configuration

// Time definitions
#define second 1000
#define minute 60000
#define hour 3600000

// BLE UUIDs - Custom service for WiFi provisioning
#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID_SSID         "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_PASSWORD     "1c95d5e3-d8f7-413a-bf3d-7a2e5d7be87e"
#define CHAR_UUID_STATUS       "d8de624e-140f-4a22-8594-e2216b84a5f2"
#define CHAR_UUID_CONTROL      "a3c87500-8ed3-4bdf-8a39-a01bebede295"

// Servo configuration
Servo servo;
const int servoPin = 9;

// Button pins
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

// WiFi and networking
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

// BLE
BLEServer* pServer = NULL;
BLECharacteristic* pCharStatus = NULL;
bool deviceConnected = false;
bool bleConfigMode = false;
unsigned long bleConfigStartTime = 0;
const unsigned long bleConfigTimeout = 5 * minute;  // 5 minutes timeout

// NTP Configuration
const char* ntpServer = NTP_SERVER;
const long gmtOffset_sec = TIMEZONE_OFFSET;
const int daylightOffset_sec = 0;

// Statistics
unsigned long totalFeedings = 0;
unsigned long manualFeedings = 0;
unsigned long autoFeedings = 0;

// Device information
String deviceID = "";
String deviceName = "";

// Function prototypes
void loadWiFiCredentials();
void saveWiFiCredentials(String ssid, String password);
void clearWiFiCredentials();
void startBLEConfigMode();
void stopBLEConfigMode();
void connectToWiFi();
void checkWiFiConnection();
void setupWebServer();
void handleRoot();
void handleStatus();
void handleDispense();
void handleConfig();
void handleNotFound();
void blinkLED(int times, int delayMs);
String getTimeString();
void checkFactoryReset();
void dispense(int dispenseTime);
void jerk();
void stop();
void buzz();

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
        // Restart advertising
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
            Serial.println("Received Password: ********");

            if (pCharStatus) {
                pCharStatus->setValue("Password received");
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

            Serial.print("Received command: ");
            Serial.println(command);

            if (command == "CONNECT") {
                if (wifiSSID.length() > 0 && wifiPassword.length() > 0) {
                    Serial.println("Attempting WiFi connection...");
                    if (pCharStatus) {
                        pCharStatus->setValue("Connecting to WiFi...");
                        pCharStatus->notify();
                    }

                    // Save credentials
                    saveWiFiCredentials(wifiSSID, wifiPassword);

                    // Try to connect
                    connectToWiFi();

                    if (wifiConnected) {
                        if (pCharStatus) {
                            String ip = WiFi.localIP().toString();
                            pCharStatus->setValue(("Connected! IP: " + ip).c_str());
                            pCharStatus->notify();
                        }
                        delay(2000);
                        stopBLEConfigMode();
                    } else {
                        if (pCharStatus) {
                            pCharStatus->setValue("WiFi connection failed");
                            pCharStatus->notify();
                        }
                    }
                } else {
                    if (pCharStatus) {
                        pCharStatus->setValue("Error: SSID or Password missing");
                        pCharStatus->notify();
                    }
                }
            } else if (command == "RESET") {
                Serial.println("Factory reset requested via BLE");
                if (pCharStatus) {
                    pCharStatus->setValue("Resetting device...");
                    pCharStatus->notify();
                }
                delay(1000);
                clearWiFiCredentials();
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
    Serial.println("PetFeeder - Nano ESP32 with BLE Setup");
    Serial.println("========================================");

    // Initialize preferences
    preferences.begin("petfeeder", false);

    // Generate device ID and name
    uint8_t mac[6];
    WiFi.macAddress(mac);
    deviceID = String(mac[0], HEX) + String(mac[1], HEX) +
               String(mac[2], HEX) + String(mac[3], HEX) +
               String(mac[4], HEX) + String(mac[5], HEX);
    deviceID.toUpperCase();
    deviceName = "PetFeeder-" + deviceID.substring(6);  // Last 6 chars

    Serial.print("Device ID: ");
    Serial.println(deviceID);
    Serial.print("Device Name: ");
    Serial.println(deviceName);

    // Configure pins
    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);
    pinMode(buttonDispensePin, INPUT_PULLUP);
    pinMode(buttonMinusPin, INPUT_PULLUP);
    pinMode(buttonPlusPin, INPUT_PULLUP);

    // Configure servo timers
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // Startup feedback
    buzz();

    // Check for factory reset button
    checkFactoryReset();

    // Load stored WiFi credentials
    loadWiFiCredentials();

    if (wifiConfigured) {
        // Try to connect with stored credentials
        Serial.println("\n>>> Found stored WiFi credentials");
        Serial.print(">>> Connecting to: ");
        Serial.println(wifiSSID);

        connectToWiFi();

        if (wifiConnected) {
            // Success - setup web server
            configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
            delay(2000);
            setupWebServer();

            Serial.println("\n>>> Web server started");
            Serial.print(">>> Access at: http://");
            Serial.println(WiFi.localIP());

            blinkLED(3, 200);
        } else {
            // Failed with stored credentials - enter BLE config mode
            Serial.println("\n>>> WiFi connection failed");
            Serial.println(">>> Entering BLE configuration mode");
            startBLEConfigMode();
        }
    } else {
        // No stored credentials - enter BLE config mode
        Serial.println("\n>>> No WiFi credentials found");
        Serial.println(">>> Entering BLE configuration mode");
        startBLEConfigMode();
    }

    Serial.println("\n========================================");
    Serial.println("Setup complete!");
    Serial.println("----------------------------------------");
    Serial.println("Controls:");
    Serial.println("- D5: Manual Dispense");
    Serial.println("- D7: Increase Serving (hold 1s) / Factory Reset (hold 5s at boot)");
    Serial.println("- D6: Decrease Serving (hold 1s)");
    Serial.println("----------------------------------------");
    Serial.print("Current serving time: ");
    Serial.print(servingTime);
    Serial.println(" ms");
    Serial.println("Ready for operation.\n");
}

void loop()
{
    // Handle BLE config mode timeout
    if (bleConfigMode) {
        if (millis() - bleConfigStartTime > bleConfigTimeout) {
            Serial.println("\n⚠ BLE configuration timeout - restarting...");
            ESP.restart();
        }

        // Blink LED slowly in config mode
        if ((millis() / 500) % 2 == 0) {
            digitalWrite(ledPin, HIGH);
        } else {
            digitalWrite(ledPin, LOW);
        }
    }

    // Handle web server if WiFi connected
    if (wifiConnected) {
        server.handleClient();

        // Periodic WiFi check
        if (millis() - lastWiFiCheck > wifiCheckInterval) {
            checkWiFiConnection();
            lastWiFiCheck = millis();
        }
    }

    // Button handling
    if (digitalRead(buttonDispensePin) == LOW) {
        Serial.println("\n*** Manual dispense button pressed ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        manualFeedings++;
        digitalWrite(ledPin, LOW);
        delay(500);
    }

    if (digitalRead(buttonPlusPin) == LOW) {
        delay(1000);
        if (digitalRead(buttonPlusPin) == LOW) {
            servingTime += servingDelta;
            Serial.print(">>> Serving time INCREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);
        }
    }

    if (digitalRead(buttonMinusPin) == LOW) {
        delay(1000);
        if (digitalRead(buttonMinusPin) == LOW) {
            servingTime -= servingDelta;
            servingTime = servingTime < minServing ? minServing : servingTime;
            Serial.print("<<< Serving time DECREASED to: ");
            Serial.print(servingTime);
            Serial.println(" ms");
            buzz();
            delay(500);
        }
    }

    // Auto-dispense
    if (millis() - lastFeeding > 12 * hour) {
        Serial.println("\n*** 12-hour auto-dispense triggered ***");
        digitalWrite(ledPin, HIGH);
        dispense(servingTime);
        autoFeedings++;
        digitalWrite(ledPin, LOW);
    }

    delay(10);
}

void loadWiFiCredentials()
{
    wifiSSID = preferences.getString("ssid", "");
    wifiPassword = preferences.getString("password", "");
    wifiConfigured = (wifiSSID.length() > 0);
}

void saveWiFiCredentials(String ssid, String password)
{
    preferences.putString("ssid", ssid);
    preferences.putString("password", password);
    wifiConfigured = true;
    Serial.println("✓ WiFi credentials saved to flash");
}

void clearWiFiCredentials()
{
    preferences.remove("ssid");
    preferences.remove("password");
    wifiConfigured = false;
    wifiSSID = "";
    wifiPassword = "";
    Serial.println("✓ WiFi credentials cleared");
}

void checkFactoryReset()
{
    Serial.println("\nChecking for factory reset...");
    Serial.println("Hold Plus button (D7) for factory reset...");

    unsigned long startTime = millis();
    bool buttonHeld = true;

    while (millis() - startTime < 5000) {
        if (digitalRead(buttonPlusPin) == HIGH) {
            buttonHeld = false;
            break;
        }

        // Blink rapidly during check
        if ((millis() - startTime) % 200 < 100) {
            digitalWrite(ledPin, HIGH);
        } else {
            digitalWrite(ledPin, LOW);
        }
        delay(10);
    }

    digitalWrite(ledPin, LOW);

    if (buttonHeld) {
        Serial.println("\n⚠ FACTORY RESET TRIGGERED!");
        blinkLED(10, 100);
        clearWiFiCredentials();
        Serial.println("Device will restart in 2 seconds...");
        delay(2000);
        ESP.restart();
    } else {
        Serial.println("✓ No factory reset requested");
    }
}

void startBLEConfigMode()
{
    bleConfigMode = true;
    bleConfigStartTime = millis();

    Serial.println("\n========================================");
    Serial.println("BLE CONFIGURATION MODE");
    Serial.println("========================================");
    Serial.print("Device Name: ");
    Serial.println(deviceName);
    Serial.println("\nTo configure WiFi:");
    Serial.println("1. Open 'nRF Connect' app on your phone");
    Serial.println("2. Scan and connect to: " + deviceName);
    Serial.println("3. Find 'PetFeeder WiFi Config' service");
    Serial.println("4. Write SSID to 'WiFi SSID' characteristic");
    Serial.println("5. Write Password to 'WiFi Password' characteristic");
    Serial.println("6. Write 'CONNECT' to 'Control' characteristic");
    Serial.println("\nTimeout: 5 minutes");
    Serial.println("========================================\n");

    // Initialize BLE
    BLEDevice::init(deviceName.c_str());

    // Create BLE Server
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());

    // Create BLE Service
    BLEService *pService = pServer->createService(SERVICE_UUID);

    // Create SSID Characteristic
    BLECharacteristic *pCharSSID = pService->createCharacteristic(
        CHAR_UUID_SSID,
        BLECharacteristic::PROPERTY_WRITE
    );
    pCharSSID->setCallbacks(new SSIDCallbacks());

    // Create Password Characteristic
    BLECharacteristic *pCharPassword = pService->createCharacteristic(
        CHAR_UUID_PASSWORD,
        BLECharacteristic::PROPERTY_WRITE
    );
    pCharPassword->setCallbacks(new PasswordCallbacks());

    // Create Status Characteristic (for feedback)
    pCharStatus = pService->createCharacteristic(
        CHAR_UUID_STATUS,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    pCharStatus->addDescriptor(new BLE2902());
    pCharStatus->setValue("Ready for configuration");

    // Create Control Characteristic
    BLECharacteristic *pCharControl = pService->createCharacteristic(
        CHAR_UUID_CONTROL,
        BLECharacteristic::PROPERTY_WRITE
    );
    pCharControl->setCallbacks(new ControlCallbacks());

    // Start the service
    pService->start();

    // Start advertising
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMinPreferred(0x12);
    BLEDevice::startAdvertising();

    Serial.println("✓ BLE advertising started");
}

void stopBLEConfigMode()
{
    if (bleConfigMode) {
        Serial.println("\n>>> Stopping BLE configuration mode");
        BLEDevice::deinit(true);
        bleConfigMode = false;
        Serial.println("✓ BLE stopped - WiFi mode active");
    }
}

void connectToWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

    Serial.print("Connecting to WiFi");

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
        Serial.println("✓ WiFi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Signal strength: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    } else {
        wifiConnected = false;
        Serial.println("✗ WiFi connection failed");
    }
}

void checkWiFiConnection()
{
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiConnected) {
            Serial.println("\n⚠ WiFi disconnected! Attempting reconnect...");
            wifiConnected = false;
        }

        wifiRetryCount++;
        if (wifiRetryCount >= 3) {
            Serial.println(">>> Full reconnect attempt");
            WiFi.disconnect();
            delay(1000);
            connectToWiFi();
            wifiRetryCount = 0;
        }
    } else {
        if (!wifiConnected) {
            Serial.println("✓ WiFi reconnected!");
            wifiConnected = true;
        }
        wifiRetryCount = 0;
    }
}

void setupWebServer()
{
    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.on("/dispense", handleDispense);
    server.on("/config", handleConfig);
    server.onNotFound(handleNotFound);
    server.begin();
}

void handleRoot()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>PetFeeder Control</title>";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f0f0f0; }";
    html += ".container { max-width: 600px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }";
    html += "h1 { color: #2ABFCF; }";
    html += ".status { background: #e8f5e9; padding: 15px; border-radius: 5px; margin: 10px 0; }";
    html += ".button { background: #2ABFCF; color: white; padding: 15px 30px; border: none; border-radius: 5px; cursor: pointer; font-size: 16px; margin: 5px; }";
    html += ".button:hover { background: #1fa0b0; }";
    html += ".stats { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin: 20px 0; }";
    html += ".stat-box { background: #f5f5f5; padding: 15px; border-radius: 5px; text-align: center; }";
    html += ".stat-value { font-size: 24px; font-weight: bold; color: #2ABFCF; }";
    html += "</style>";
    html += "<script>";
    html += "function dispense() { fetch('/dispense').then(() => { alert('Dispensing!'); location.reload(); }); }";
    html += "setInterval(() => { location.reload(); }, 30000);";
    html += "</script>";
    html += "</head><body>";
    html += "<div class='container'>";
    html += "<h1>🐾 PetFeeder Control Panel 🐾</h1>";
    html += "<div class='status'>";
    html += "<strong>Device:</strong> " + deviceName + "<br>";
    html += "<strong>Time:</strong> " + getTimeString() + "<br>";
    html += "<strong>Signal:</strong> " + String(WiFi.RSSI()) + " dBm<br>";
    html += "<strong>Uptime:</strong> " + String(millis() / 1000) + "s<br>";
    html += "<strong>Last Feed:</strong> " + String((millis() - lastFeeding) / 1000) + "s ago";
    html += "</div>";
    html += "<div class='stats'>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(totalFeedings) + "</div>Total</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(manualFeedings) + "</div>Manual</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(autoFeedings) + "</div>Auto</div>";
    html += "<div class='stat-box'><div class='stat-value'>" + String(servingTime) + "ms</div>Serving</div>";
    html += "</div>";
    html += "<button class='button' onclick='dispense()'>🍽️ Feed Now</button>";
    html += "<button class='button' onclick='location.reload()'>🔄 Refresh</button>";
    html += "</div></body></html>";

    server.send(200, "text/html; charset=UTF-8", html);
}

void handleStatus()
{
    String json = "{";
    json += "\"deviceId\":\"" + deviceID + "\",";
    json += "\"deviceName\":\"" + deviceName + "\",";
    json += "\"uptime\":" + String(millis() / 1000) + ",";
    json += "\"wifiRSSI\":" + String(WiFi.RSSI()) + ",";
    json += "\"servingTime\":" + String(servingTime) + ",";
    json += "\"lastFeeding\":" + String((millis() - lastFeeding) / 1000) + ",";
    json += "\"totalFeedings\":" + String(totalFeedings) + ",";
    json += "\"manualFeedings\":" + String(manualFeedings) + ",";
    json += "\"autoFeedings\":" + String(autoFeedings) + ",";
    json += "\"time\":\"" + getTimeString() + "\"";
    json += "}";

    server.send(200, "application/json", json);
}

void handleDispense()
{
    Serial.println("\n*** Remote dispense via web ***");
    digitalWrite(ledPin, HIGH);
    dispense(servingTime);
    manualFeedings++;
    digitalWrite(ledPin, LOW);
    server.send(200, "text/plain", "Dispensing...");
}

void handleConfig()
{
    if (server.hasArg("servingTime")) {
        int newTime = server.arg("servingTime").toInt();
        if (newTime >= minServing && newTime <= 5000) {
            servingTime = newTime;
            server.send(200, "text/plain", "Updated");
            return;
        }
    }
    server.send(400, "text/plain", "Invalid");
}

void handleNotFound()
{
    server.send(404, "text/plain", "404: Not Found");
}

void dispense(int dispenseTime)
{
    lastFeeding = millis();
    totalFeedings++;

    Serial.println("========================================");
    Serial.print("DISPENSING - Time: ");
    Serial.print(dispenseTime);
    Serial.println(" ms");
    Serial.println("----------------------------------------");

    servo.attach(servoPin);
    int pulseCount = 0;

    for (; dispenseTime > 0; dispenseTime -= jerkPeriod) {
        pulseCount++;
        int stepTime = (dispenseTime >= jerkPeriod) ? jerkPeriod : dispenseTime;

        Serial.print("Pulse #");
        Serial.print(pulseCount);
        Serial.print(": ");
        Serial.print(stepTime);
        Serial.println(" ms");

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
