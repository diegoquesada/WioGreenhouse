#pragma once

#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <DHT.h>
#include <PubSubClient.h>
#include "WioGreenhouseDeviceMgr.h"
#include "WioGreenhouseServer.h"

class WioGreenhouseApp {
public:
    WioGreenhouseApp();

    void setup();
    void loop();

    String getVersionStr() const;
    bool isWifiConnected() const { return _wifiConnected; }
    bool isMqttConnected() const { return _mqttConnected; }
    uint32_t getSerialNumber() const;
    String getIP() const { return WiFi.localIP().toString(); }
    String getMAC() const { return WiFi.macAddress(); }
    uint8_t getSensorsStatus() const { return _devices.getSensorsStatus(); }

    String getBootReasonString() const;
    String getDate() const;
    String getTime() const; /// Returns the current time in HH:MM:SS format
    String getBootupTime(); /// Returns the time elapsed since last bootup
    String getDeviceName() const { return String(_deviceName); }
    void printTime(); /// Prints the current internal time since boot on the serial

    bool isRelayOn(uint8_t relayIndex) const { return _relayState[relayIndex]; }
    bool getRelayOverride(uint8_t relayIndex) const { return _relayOverride[relayIndex]; }
    unsigned long getRelayDelay(uint8_t relayIndex) const { return _relayTimer[relayIndex].getDelay(); }
    unsigned long setRelay(uint8_t relayIndex, bool on, unsigned long delay);

    bool isFanOn() const { return _fanOn; }
    unsigned long setFan(bool on, unsigned long delay);
    uint8_t getFanHumidityThreshold() const { return _fanHumidityThreshold; }

    WioGreenhouseDeviceMgr& getDevices() { return _devices; }
    static WioGreenhouseApp& getApp() { return *_singleton; }

private:
    void initWifi();
    void initmDNS();
    bool connectMQTT();
    bool initHTTPServer();
    bool pushUpdate(const char *topic, const char *json, bool retained = false);
    bool updateRelay(uint8_t relayIndex);
    bool updateFan();

    void getSensorsJson(char *jsonOut, size_t bufferSize) const;
    void getRelaysJson(char *jsonOut, size_t bufferSize) const;

    static void mqttCallback(char* topic, byte* payload, unsigned int length);
    void handleMQTTMessage(char* topic, byte* payload, unsigned int length);

private:
    static WioGreenhouseApp *_singleton;

    bool _wifiConnected = false;
    bool _mqttConnected = false;

    bool _powerSavingEnabled = false;   /// If true, the device will go to sleep after taking and sending measurements.
    const unsigned long POWER_INTERVAL = 30 * 1000; /// In power saving mode, turn off after this interval
    TimerCounter _powerTimer;

    const int8_t RELAY_ALWAYSON = -1;
    const unsigned long RELAY_OVERRIDE = 30 * 60 * 1000; /// If relay overriden via API, this is how long the override will hold.
    bool _relayState[2] = { false, false };
    unsigned char _relayOverride[2] = { 0, 0 }; /// 0 if not overridden (driven by time), 1 is override on, 2 is override off
    TimerCounter _relayTimer[2] = { RELAY_OVERRIDE, RELAY_OVERRIDE };
    int8_t relayOnTime[2] = { RELAY_ALWAYSON, 6 }; /// Hour of the day when the relay should be on; RELAY_ALWAYSON for always on.
    int8_t relayOffTime[2] = { RELAY_ALWAYSON, 20 }; /// Hour of the day when the relay should be off.

    char _deviceName[20] = { 0 };

    const unsigned long FAN_INTERVAL = 2 * 60 * 1000; /// How often to turn the fan on/off, in ms
    const unsigned long FAN_OVERRIDE = 5 * 60 * 1000; /// If fan overriden via API, this is how long the override will hold.
    TimerCounter _fanTimer; // Timer for fan control
    TimerCounter _fanOverrideTimer; // Timer for fan override
    bool         _fanOn = false; // Current state of the fan
    uint8_t      _fanOverride = 0; // 0 if not overridden (driven by humidity), 1 is override on, 2 is override off
    uint8_t      _fanHumidityThreshold = 40; // Humidity threshold for turning the fan on

    WiFiClient   _wifiClient;
    PubSubClient _pubSubClient;

    const unsigned long DEFAULT_UPDATE_INTERVAL = 5 * 60 * 1000; /// Default sensor update frequency - 5 min
    WioGreenhouseDeviceMgr _devices;

    WioGreenhouseServer _webServer;
};
