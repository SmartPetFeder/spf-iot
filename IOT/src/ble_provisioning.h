#ifndef BLE_PROVISIONING_H
#define BLE_PROVISIONING_H

#include <Arduino.h>
#include <WiFi.h>

/**
 * BLE Provisioning Module
 *
 * Allows WiFi configuration via Bluetooth Low Energy.
 *
 * Usage:
 *   BLEProvisioning::init();      // Initialize BLE
 *   BLEProvisioning::start();     // Start advertising
 *   // In loop:
 *   BLEProvisioning::loop();      // Handle BLE events
 */

namespace BLEProvisioning {
    /**
     * Initialize BLE provisioning service
     */
    void init();

    /**
     * Start BLE advertising (makes device discoverable)
     */
    void start();

    /**
     * Stop BLE advertising
     */
    void stop();

    /**
     * Check if provisioning is active
     */
    bool isActive();

    /**
     * Check if a BLE client is connected
     */
    bool isDeviceConnected();

    /**
     * Update device information characteristic
     */
    void updateDeviceInfo();

    /**
     * Update WiFi connection status characteristic
     */
    void updateWiFiStatus(bool connected, String ssid, String ip, String error);

    /**
     * Handle BLE events (call in main loop)
     */
    void loop();
}

/**
 * Attempt to connect to WiFi with received credentials
 * (Called automatically when credentials are received)
 */
void attemptWiFiConnection();

#endif // BLE_PROVISIONING_H
