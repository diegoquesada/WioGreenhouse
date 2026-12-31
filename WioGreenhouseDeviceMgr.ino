/**
 * WioGreenhouseDeviceMgr.ino
 * Definition of WioGreenhouseDeviceMgr class.
 * (c) 2025 Diego Quesada
*/

#include "WioGreenhouseDeviceMgr.h"
#include "WioGreenhouseApp.h"
//#include <Digital_Light_TSL2561.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2561_U.h>
#include <DFRobot_BMP3XX.h>

const int dhtPin = 14;

Adafruit_TSL2561_Unified tsl = Adafruit_TSL2561_Unified(TSL2561_ADDR_LOW, 12345);

DFRobot_BMP388_I2C pressureSensor(&Wire, pressureSensor.eSDOGND);

WioGreenhouseDeviceMgr::WioGreenhouseDeviceMgr(unsigned long updateInterval) :
    _updateTimer(updateInterval),
    _dht(dhtPin, DHT11)
{

}

void WioGreenhouseDeviceMgr::setup()
{
  Wire.begin();
  Wire.setTimeout(1000); // Timeout I2C operations to prevent hangs
  _dht.begin();

  _luxSensorAvailable = tsl.begin();
  if (!_luxSensorAvailable)
  {
    Serial.println("TSL2561 not found.");
  }
  else
  {
    tsl.setGain(TSL2561_GAIN_1X);
    tsl.setIntegrationTime(TSL2561_INTEGRATIONTIME_101MS);
    Serial.printf("Found TSL2561 sensor at 0x%x.\n", TSL2561_ADDR_LOW);
  }

  initPressureSensor();
}

uint8_t WioGreenhouseDeviceMgr::initPressureSensor()
{
  int32_t res;
  uint8_t attempts = 0;
  while ((res = pressureSensor.begin()) == ERR_DATA_BUS && attempts < 3)
  {
    attempts++;
    delay(1000);
  }

  if (res == ERR_DATA_BUS)
  {
    Serial.println("BMP388 Data bus error.");
    return 1;
  }
  else if (res == ERR_IC_VERSION)
  {
    Serial.println("BMP388 chip versions don't match.");
    return 2;
  }

  attempts = 0;
  while (!pressureSensor.setSamplingMode(pressureSensor.eLowPrecision) && attempts < 3)
  {
    res = -10;
    Serial.println("BMP388 failed to set sampling mode, retrying.");
    attempts++;
    delay(3000);
  }

  if (res != ERR_OK)
  {
    return 2;
  }

  _pressureSensorAvailable = true;

  Serial.printf("Found BMP388 sensor at 0x%x.\n", DFROBOT_BMP3XX_I2C_ADDR_SDO_GND);

  return 0;
}

//--------------------------------------------------------------------------------
// Sensor updates

/**
 * Takes readings from temp, humidity and lux sensors.
 * Updates sensorsOK global variable to indicate whether all sensors are working properly.
 * @return 0 if at least one sensor could not be retrieved successfully
 *         1 if all sensors were retrieved successfully
 *         2 if it is not yet time to update
 */
uint8_t WioGreenhouseDeviceMgr::updateSensors()
{
  if (_updateTimer.IsItTime())
  {
    WioGreenhouseApp::getApp().printTime();

    if (!_dht.readTempAndHumidity(_temp_hum_val))
    {
      _sensorsStatus = SENSORS_STATUS_TEMPHUMOK;

      Serial.print("Humidity: ");
      Serial.print(_temp_hum_val[0]);
      Serial.print(" %  Temperature: ");
      Serial.print(_temp_hum_val[1]);
      Serial.print(" *C  ");
    }
    else
    {
      Serial.print("Failed to get temperature and humidity.");
      _temp_hum_val[0] = _temp_hum_val[1] = 0.0;
      _sensorsStatus = SENSORS_STATUS_ERROR;
    }

    if (_luxSensorAvailable)
    {
      sensors_event_t event;
      if (tsl.getEvent(&event))
      {
        _lux = event.light;
        _sensorsStatus |= SENSORS_STATUS_LIGHTOK;
        
        Serial.printf("Lux: %.2f lx  ", _lux);
      }
      else
      {
        // Sensor saturated.
        // TODO: implement automatic gain/integration adjustments.
        _lux = 0.0;
      }
    }
    else
    {
      _lux = 0.0;
    }

    if (_pressureSensorAvailable)
    {
      _pressure = pressureSensor.readPressPa();
      _sensorsStatus |= SENSORS_STATUS_PRESSUREOK;

      Serial.printf("Pressure: %.2f kPa", _pressure/1000);
    }
    else
    {
      _pressure = 0.0;
    }

    Serial.println();

    _updateTimer.Reset();

    return (_sensorsStatus != SENSORS_STATUS_ERROR); // Return success=1 or failure=0
  }
  else
  {
    return 2; // A return value of 2 means we didn't update the sensors
  }
}

void WioGreenhouseDeviceMgr::setUpdateInterval(unsigned long interval)
{
  // Minimum: 30 seconds, maximum: 1 hour
  if (interval >= 30 * 1000 && interval <= 60 * 60 * 1000)
  {
    _updateTimer.setDelay(interval);
    _updateTimer.Reset();
  }
}
