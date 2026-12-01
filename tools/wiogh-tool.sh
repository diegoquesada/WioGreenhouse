#!/bin/bash

echo "WioGreenhouse Management Tool v0.1"

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <command>"
  echo "Commands:"
  echo "  status - Get the status of the WioGreenhouse device"
  echo "  date   - Get the current date and time from the device"
  echo "  sensors - Get the sensor readings from the device"
  echo "  on     - Turn on the relay"
  echo "  off    - Turn off the relay"
  echo "  powerSaving - Enable/disable power saving mode"
  echo "  deviceName - Set device name"
  echo "  sysInfo - Get system information via MQTT"
  exit 1
fi

case "$1" in
  status)
    curl http://192.168.1.89/status
    ;;
  date)
    curl http://192.168.1.89/date
    ;;
  sensors)
    curl http://192.168.1.89/sensors
    ;;
  on)
    if [ "$#" -lt 2 ]; then
      echo "Usage: $0 on <relayIndex>"
      exit 1
    fi
    curl -X POST -d "on=yes&relayIndex=$2" http://192.168.1.89/setRelay
    ;;
  off)
    if [ "$#" -lt 2 ]; then
      echo "Usage: $0 off <relayIndex>"
      exit 1
    fi
    curl -X POST -d "on=no&relayIndex=$2" http://192.168.1.89/setRelay
    ;;
  powerSaving)
    if [ "$#" -lt 4 ]; then
      echo "Usage: $0 powerSaving <on|off> username password"
      exit 1
    fi
    CONFIG="{ \"powerSaving\": $2 }"
    mosquitto_pub -h 192.168.1.88 -u $3 -P $4 -t "wioLink/c29e0b6e/config" -m "$CONFIG"
    ;;
  deviceName)
    if [ "$#" -lt 4 ]; then
      echo "Usage: $0 deviceName <name> username password"
      exit 1
    fi
    CONFIG="{ \"deviceName\": \"$2\" }"
    mosquitto_pub -h 192.168.1.88 -u $3 -P $4 -t "wioLink/c29e0bc7/config" -m "$CONFIG"
    ;;
  sysInfo)
    if [ "$#" -lt 3 ]; then
      echo "Usage: $0 sysInfo username password"
      exit 1
    fi
    #mosquitto_sub -h 192.168.1.88 -u $2 -P $3 -t "wioLink/c29e0b6e/sysInfo" 
    mosquitto_sub -h 192.168.1.88 -u $2 -P $3 -t "wioLink/c29e0bc7/sysInfo" 
    ;;
  *)
    echo "Unknown command: $1"
    exit 1
    ;;
esac