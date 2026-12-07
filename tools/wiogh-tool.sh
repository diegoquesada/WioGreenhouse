#!/bin/bash

# WioGreenhouse Management Tool
# Shell utility to interact with the WioGreenhouse device via REST and MQTT.
# This tool requires curl and the mosquitto-clients package.

# To use, insert appropriate values for WIO_IP and WIO_MAC
BROKER_IP=""
WIO_IP=""
WIO_MAC=""

echo "WioGreenhouse Management Tool v0.1"

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <command>"
  echo "Commands:"
  echo "  status    - Get the status of the WioGreenhouse device"
  echo "  date      - Get the current date and time from the device"
  echo "  sensors   - Get the sensor readings from the device"
  echo "  on        - Turn on the relay"
  echo "  off       - Turn off the relay"
  echo "  fan       - Turn the fan on/off"
  echo "  powerSave - Enable/disable power saving mode"
  echo "  deviceName - Set the device name"
  echo "  sysInfo   - Get system information via MQTT"
  echo "  sensorsub - Subscribe to sensor updates via MQTT"
  exit 1
fi

case "$1" in
  status)
    curl http://$WIO_IP/status
    ;;
  date)
    curl http://$WIO_IP/date
    ;;
  sensors)
    curl http://$WIO_IP/sensors
    ;;
  on)
    if [ "$#" -lt 2 ]; then
      echo "Usage: $0 on <relayIndex>"
      exit 1
    fi
    curl -X POST -d "on=yes&relayIndex=$2" http://$WIO_IP/setRelay
    ;;
  off)
    if [ "$#" -lt 2 ]; then
      echo "Usage: $0 off <relayIndex>"
      exit 1
    fi
    curl -X POST -d "on=no&relayIndex=$2" http://$WIO_IP/setRelay
    ;;
  fan)
    if [ "$#" -lt 3 ]; then
      echo "Usage: $0 fan <on|off> <delay>"
      exit 1
    fi
    curl -X POST -d "on=$2&delay=$3" http://$WIO_IP/setFan
    #CONFIG="{ \"fan\": { \"state\": \"$2\" } }"
    #mosquitto_pub -h $BROKER_IP -u $3 -P $4 -t "wioLink/$WIO_MAC/config" -m "$CONFIG"
    #echo "Config topic $CONFIG sent to $WIO_MAC"
    ;;
  powerSave)
    if [ "$#" -lt 4 ]; then
      echo "Usage: $0 powerSave <on|off> username password"
      exit 1
    fi
    CONFIG="{ \"powerSaving\": $2 }"
    mosquitto_pub -h $BROKER_IP -u $3 -P $4 -t "wioLink/$WIO_MAC/config" -m "$CONFIG"
    ;;
  deviceName)
    if [ "$#" -lt 4 ]; then
      echo "Usage: $0 deviceName <name> username password"
      exit 1
    fi
    CONFIG="{ \"deviceName\": \"$2\" }"
    mosquitto_pub -h $BROKER_IP -u $3 -P $4 -t "wioLink/$WIO_MAC/config" -m "$CONFIG"
    ;;
  sysInfo)
    if [ "$#" -lt 3 ]; then
      echo "Usage: $0 sysInfo username password"
      exit 1
    fi
    mosquitto_sub -h $BROKER_IP -u $2 -P $3 -C 1 -t "wioLink/$WIO_MAC/sysInfo" 
    ;;
  sensorSub)
    mosquitto_sub -h $BROKER_IP -u $2 -P $3 -t "wioLink/$WIO_MAC/sensors"
    ;;
  *)
    echo "Unknown command: $1"
    exit 1
    ;;
esac
