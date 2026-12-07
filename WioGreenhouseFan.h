#pragma once

#include "TimerCounter.h"

/**
 * Controls fan operation.
 */
class WioGreenhouseFan
{
public:
    WioGreenhouseFan(int fanPin);

    bool IsFanOn() const { return _fanOn; }
    unsigned long setFan(bool on, unsigned long delay);
    bool IsFanOverridden() const { return _fanOverride != 0; }

    uint8_t getHumidityThreshold() const { return _fanHumidityThreshold; }
    void setHumidityThreshold(uint8_t humidityThreshold);

    void setOverride(bool overrideOn);

    uint8_t getMinimumRun() const { return _fanMinimumRun; }
    void setMinimumRun(uint8_t minimumRun);

    bool updateFan();

private:
    const unsigned long FAN_INTERVAL = 5 * 60 * 1000; /// How often to turn the fan on/off, in ms
    const unsigned long FAN_OVERRIDE = 5 * 60 * 1000; /// If fan overriden via API, this is how long the override will hold.

    int          _fanPin;

    TimerCounter _fanTimer;         /// Timer for fan control
    TimerCounter _fanOverrideTimer; /// Timer for fan override
    bool         _fanOn = false;    /// Current state of the fan
    uint8_t      _fanOverride = 0;  /// 0 if not overridden (driven by humidity), 1 is override on, 2 is override off
    uint8_t      _fanHumidityThreshold = 40; /// Humidity threshold for turning the fan on
    
    uint16_t     _fanMinimumRun = 5; /// Minimum number of minutes the fan should run every hour
    uint32_t     _fanLastRun = 0;   /// Last time the fan run, in milliseconds from boot
};
