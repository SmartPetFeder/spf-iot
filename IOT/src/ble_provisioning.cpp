#include "ble_provisioning.h"
#include "config.h"
#include "wifi_manager.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>

// BLE Service and Characteristic UUIDs
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define WIFI_SSID_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define WIFI_PASS_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a9"
#define WIFI_STATUS_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26aa"
#define DEVICE_INFO_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26ab"

BLEServer* pServer = nullptr;
BLECharacteristic* pWiFiSSIDChar = nullptr;
BLECharacteristic* pWiFiPasswordChar = nullptr;
BLECharacteristic* pWiFiStatusChar = nullptr;
BLECharacteristic* pDeviceInfoChar = nullptr;

bool deviceConnected = false;
bool provisioningActive = false;
String receivedSSID = "";
String receivedPassword = "";

class ServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("BLE Client Connected");
    }

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("BLE Client Disconnected");

        // Restart advertising
        if (provisioningActive) {
            BLEDevice::startAdvertising();
        }
    }
};

class WiFiSSIDCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            receivedSSID = String(value.c_str());
            Serial.println("Received SSID: " + receivedSSID);
        }
    }
};

class WiFiPasswordCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            receivedPassword = String(value.c_str());
            Serial.println("Received Password: ********");

            // Once we have both SSID and password, attempt to connect
            if (receivedSSID.length() > 0 && receivedPassword.length() > 0) {
                attemptWiFiConnection();
            }
        }
    }
};

void BLEProvisioning::init() {
    Serial.println("Initializing BLE Provisioning...");

    // Create BLE Device
    String deviceName = "PetFeeder_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    BLEDevice::init(deviceName.c_str());

    // Create BLE Server
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());

    // Create BLE Service
    BLEService* pService = pServer->createService(SERVICE_UUID);

    // Create WiFi SSID Characteristic
    pWiFiSSIDChar = pService->createCharacteristic(
        WIFI_SSID_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE
    );
    pWiFiSSIDChar->setCallbacks(new WiFiSSIDCallbacks());

    // Create WiFi Password Characteristic
    pWiFiPasswordChar = pService->createCharacteristic(
        WIFI_PASS_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE
    );
    pWiFiPasswordChar->setCallbacks(new WiFiPasswordCallbacks());

    // Create WiFi Status Characteristic (for notifications)
    pWiFiStatusChar = pService->createCharacteristic(
        WIFI_STATUS_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pWiFiStatusChar->addDescriptor(new BLE2902());

    // Create Device Info Characteristic (read-only)
    pDeviceInfoChar = pService->createCharacteristic(
        DEVICE_INFO_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ
    );

    // Set device info
    updateDeviceInfo();

    // Start service
    pService->start();

    // Start advertising
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);  // For iPhone connection optimization
    pAdvertising->setMinPreferred(0x12);

    Serial.println("BLE Service Started");
}

void BLEProvisioning::start() {
    if (!provisioningActive) {
        provisioningActive = true;
        BLEDevice::startAdvertising();
        Serial.println("BLE Provisioning Started - Device is discoverable");

        // Update WiFi status to show we're in provisioning mode
        updateWiFiStatus(false, "", "", "In provisioning mode");
    }
}

void BLEProvisioning::stop() {
    if (provisioningActive) {
        provisioningActive = false;
        BLEDevice::getAdvertising()->stop();
        Serial.println("BLE Provisioning Stopped");
    }
}

bool BLEProvisioning::isActive() {
    return provisioningActive;
}

bool BLEProvisioning::isDeviceConnected() {
    return deviceConnected;
}

void BLEProvisioning::updateDeviceInfo() {
    StaticJsonDocument<256> doc;
    doc["device_id"] = Config::getDeviceID();
    doc["firmware_version"] = FIRMWARE_VERSION;
    doc["hardware_version"] = "v1.0";

    String jsonString;
    serializeJson(doc, jsonString);

    if (pDeviceInfoChar) {
        pDeviceInfoChar->setValue(jsonString.c_str());
    }
}

void BLEProvisioning::updateWiFiStatus(bool connected, String ssid, String ip, String error) {
    StaticJsonDocument<256> doc;
    doc["connected"] = connected;
    if (ssid.length() > 0) doc["ssid"] = ssid;
    if (ip.length() > 0) doc["ip"] = ip;
    if (error.length() > 0) doc["error"] = error;

    String jsonString;
    serializeJson(doc, jsonString);

    if (pWiFiStatusChar) {
        pWiFiStatusChar->setValue(jsonString.c_str());

        // Notify if client is subscribed
        if (deviceConnected) {
            pWiFiStatusChar->notify();
        }
    }

    Serial.println("WiFi Status Updated: " + jsonString);
}

void attemptWiFiConnection() {
    Serial.println("Attempting WiFi connection...");

    // Update status: Connecting
    BLEProvisioning::updateWiFiStatus(false, receivedSSID, "", "Connecting...");

    // Attempt to connect to WiFi
    WiFi.begin(receivedSSID.c_str(), receivedPassword.c_str());

    // Wait for connection (max 30 seconds)
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 60) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi Connected!");
        String ipAddress = WiFi.localIP().toString();

        // Save credentials to config
        Config::setWiFiSSID(receivedSSID);
        Config::setWiFiPassword(receivedPassword);
        Config::save();

        // Update status: Connected
        BLEProvisioning::updateWiFiStatus(true, receivedSSID, ipAddress, "");

        // Stop provisioning after successful connection
        delay(2000); // Give client time to receive status
        BLEProvisioning::stop();
    } else {
        Serial.println("\nWiFi Connection Failed!");

        // Update status: Failed
        String error = "Connection failed. Please check SSID and password.";
        BLEProvisioning::updateWiFiStatus(false, receivedSSID, "", error);

        // Clear credentials
        receivedSSID = "";
        receivedPassword = "";
    }
}

void BLEProvisioning::loop() {
    // Handle BLE events
    if (provisioningActive) {
        // Auto-stop provisioning after WiFi is connected
        if (WiFi.status() == WL_CONNECTED && deviceConnected) {
            delay(5000); // Give client time to complete
            stop();
        }
    }
}
