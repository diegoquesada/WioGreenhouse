#include "WioGreenhouseFan.h"
#include "WioGreenhouseApp.h"
#include <ArduinoJson.h>

WioGreenhouseFan::WioGreenhouseFan(int fanPin) :
    _fanPin(fanPin),
    _fanTimer(FAN_INTERVAL),
    _fanOverrideTimer(FAN_OVERRIDE)
{
}

/**
 * Turns the fan on or off for a specified amount of time.
 * @param on    true to turn fan ON, false to turn OFF
 * @param delay Amount of time that the fan will remain overridden, in ms. Pass 0 to leave delay unchanged.
 */
unsigned long WioGreenhouseFan::setFan(bool on, unsigned long delay)
{
  _fanOn = on;
  digitalWrite(_fanPin, _fanOn ? HIGH : LOW);
  _fanOverride = _fanOn ? 1 : 2;

  unsigned long newDelay = delay == 0 ? FAN_OVERRIDE : delay;
  _fanOverrideTimer.setDelay(newDelay);
  _fanOverrideTimer.Reset();

  return newDelay;
}

void WioGreenhouseFan::setHumidityThreshold(uint8_t humidityThreshold)
{
  if (humidityThreshold > 20 && humidityThreshold <= 80)
  {
    _fanHumidityThreshold = humidityThreshold;
  }
}

void WioGreenhouseFan::setOverride(bool overrideOn)
{
  _fanOn = overrideOn;
  digitalWrite(_fanPin, overrideOn ? HIGH : LOW);
  _fanOverride = overrideOn ? 1 : 2;
  _fanOverrideTimer.Reset();
}

void WioGreenhouseFan::setMinimumRun(uint8_t minimumRun)
{
  if (minimumRun > 1 && minimumRun < 30)
  {
    _fanMinimumRun = minimumRun;
  }
}

/**
 * Evaluate conditions that drive fan operation, and trigger on or off as needed.
 * The fan will turned ON (or kept ON) if:
 * - It has been overriden to be on and the override timer has not expired.
 * - The humidity threshold has been exceeded.
 * - The fan has been off for more than a specified maximum running time per hour.
 * The fan will be turned OFF (or kept OFF) if:
 * - It has been overriden to be off and the override timer has not expired.
 * - The fan has run for the required FAN_INTERVAL time.
 */
bool WioGreenhouseFan::updateFan()
{
  if (_fanOverride != 0)
  {
    if (_fanOverrideTimer.IsItTime())
    {
      // Clear the current override and fall through to normal operation down below.
      _fanOverride = 0;
      _fanTimer.Set();

      WioGreenhouseApp::getApp().printTime();
      Serial.println("Fan override has expired, setting back.");
    }
    else
    {
      return false; // Fan is overridden, don't change state.
    }
  }

  if (_fanOn)
  {
    if (_fanTimer.IsItTime())
    {
        // Running timer expired, turn the fan off and record last time it run.
        digitalWrite(_fanPin, LOW);
        _fanLastRun = millis();
        _fanOn = false;

        WioGreenhouseApp::getApp().printTime();
        Serial.println("Turning fan OFF due to timer expiry.");
        return true;
    }
  }
  else
  {
    // Check if high humidity requires the fan to run.
    float humidity = WioGreenhouseApp::getApp().getDevices().getHum();
    if (humidity > _fanHumidityThreshold)
    {
        digitalWrite(_fanPin, HIGH);
        _fanTimer.Reset();
        _fanOn = true;

        WioGreenhouseApp::getApp().printTime();
        Serial.println("Turning fan ON due to high humidity.");
        return true;
    }
    else
    {
      // Check if the fan has been off for longer than required by our
      // minimum runtime threshold.
      unsigned long maxTimeOff = (unsigned long)(60 - _fanMinimumRun) * 60 * 1000;
      if ((millis() - _fanLastRun) > maxTimeOff)
      {
        digitalWrite(_fanPin, HIGH);
        _fanTimer.Reset();
        _fanOn = true;

        WioGreenhouseApp::getApp().printTime();
        Serial.println("Turning fan ON due to required minimum runtime.");
        return true;
      }
    }
  }
  
  return false; // No changes made.
}
