#pragma once

#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <DHT.h>
#include <PubSubClient.h>
#include "WioGreenhouseDeviceMgr.h"
#include "WioGreenhouseServer.h"
#include "WioGreenhouseFan.h"

class WioGreenhouseApp {
public:
    static const int8_t RELAY_ALWAYSON = -1;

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

    bool isRelayOn(uint8_t relayIndex) const
        { return relayIndex < 2 ? _relayState[relayIndex] : false; }
    bool getRelayOverride(uint8_t relayIndex) const
        { return relayIndex < 2 ? _relayOverride[relayIndex] : false; }
    unsigned long getRelayDelay(uint8_t relayIndex) const
        { return relayIndex < 2 ? _relayTimer[relayIndex].getDelay() : 0; }
    unsigned long setRelay(uint8_t relayIndex, bool on, unsigned long delay);
    int8_t getRelayOnTime(uint8_t relayIndex) const
        { return relayIndex < 2 ? _relayOnTime[relayIndex] : RELAY_ALWAYSON; }
    int8_t getRelayOffTime(uint8_t relayIndex) const
        { return relayIndex < 2 ? _relayOffTime[relayIndex] : RELAY_ALWAYSON; }

    bool isFanOn() const { return _fan.IsFanOn(); }
    unsigned long setFan(bool on, unsigned long delay) { return _fan.setFan(on, delay); }
    uint8_t getFanHumidityThreshold() const { return _fan.getHumidityThreshold(); }
    uint8_t getFanMinimumRun() const { return _fan.getMinimumRun(); }

    WioGreenhouseDeviceMgr& getDevices() { return _devices; }
    static WioGreenhouseApp& getApp() { return *_singleton; }

private:
    void initWifi();
    void initmDNS();
    bool connectMQTT();
    bool initHTTPServer();
    bool pushUpdate(const char *topic, const char *json, bool retained = false);
    bool updateRelay(uint8_t relayIndex);

    void getSensorsJson(char *jsonOut, size_t bufferSize) const;
    void getRelaysJson(char *jsonOut, size_t bufferSize) const;
    void getFansJson(char *jsonOut, size_t bufferSize) const;

    static void mqttCallback(char* topic, byte* payload, unsigned int length);
    void handleMQTTMessage(char* topic, byte* payload, unsigned int length);

private:
    static WioGreenhouseApp *_singleton;

    bool _wifiConnected = false;
    bool _mqttConnected = false;

    bool _powerSavingEnabled = false;   /// If true, the device will go to sleep after taking and sending measurements.
    const unsigned long POWER_INTERVAL = 30 * 1000; /// In power saving mode, turn off after this interval
    TimerCounter _powerTimer;

    const unsigned long RELAY_OVERRIDE = 30 * 60 * 1000; /// If relay overriden via API, this is how long the override will hold.
    bool _relayState[2] = { false, false };
    unsigned char _relayOverride[2] = { 0, 0 }; /// 0 if not overridden (driven by time), 1 is override on, 2 is override off
    TimerCounter _relayTimer[2] = { RELAY_OVERRIDE, RELAY_OVERRIDE };
    int8_t _relayOnTime[2] = { RELAY_ALWAYSON, 6 }; /// Hour of the day when the relay should be on; RELAY_ALWAYSON for always on.
    int8_t _relayOffTime[2] = { RELAY_ALWAYSON, 20 }; /// Hour of the day when the relay should be off.

    char _deviceName[20] = { 0 };

    WioGreenhouseFan _fan;

    WiFiClient   _wifiClient;
    PubSubClient _pubSubClient;

    const unsigned long DEFAULT_UPDATE_INTERVAL = 5 * 60 * 1000; /// Default sensor update frequency - 5 min
    WioGreenhouseDeviceMgr _devices;

    WioGreenhouseServer _webServer;
};
