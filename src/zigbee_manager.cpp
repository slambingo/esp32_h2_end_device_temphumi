// zigbee_manager.cpp
#ifndef ZIGBEE_MODE_ED
#error "Zigbee end device mode is not selected (-DZIGBEE_MODE_ED)"
#endif

#include <Arduino.h>
#include <esp_task_wdt.h>
#include "Zigbee.h"
#include "zigbee_manager.h"

#define TEMP_SENSOR_ENDPOINT_NUMBER 10
#define RGB_LED_PIN 8
#define BOOT_BUTTON_PIN 9
#define DISCONNECT_REBOOT_MS 30000UL

ZigbeeTempSensor zbTempSensor = ZigbeeTempSensor(TEMP_SENSOR_ENDPOINT_NUMBER);
static unsigned long disconnectStartTime = 0;

void initZigbee() {
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  rgbLedWrite(RGB_LED_PIN, 0, 0, 40); // Blue: Searching/Connecting

  zbTempSensor.setManufacturerAndModel("AUAXIA", "H2-AM2301-Node");
  zbTempSensor.setMinMaxValue(-40, 80);
  zbTempSensor.setTolerance(0.5);
  zbTempSensor.addHumiditySensor(0, 100, 1.0);

  Zigbee.addEndpoint(&zbTempSensor);
  if (!Zigbee.begin()) {
    Serial.println("Zigbee stack failed to start! Rebooting...");
    ESP.restart();
  }

  Serial.println("Scanning for Zigbee Coordinator...");
  unsigned long connectStart = millis();
  while (!Zigbee.connected()) {
    esp_task_wdt_reset();
    if (millis() - connectStart > 60000UL) {
      Serial.println("Pairing timeout. Rebooting...");
      ESP.restart();
    }
    delay(250);
  }

  Serial.println("Connected to Zigbee network!");
  rgbLedWrite(RGB_LED_PIN, 0, 40, 0); // Green: Connected

  // Event-driven + Heartbeat reporting: min 2s, max 60s, delta 0.5°C / 1.0% RH
  zbTempSensor.setReporting(2, 60, 0.5);
  zbTempSensor.setHumidityReporting(2, 60, 1.0);
}

void maintainZigbeeConnection() {
  if (!Zigbee.connected()) {
    rgbLedWrite(RGB_LED_PIN, 0, 0, 40); // Blue: Reconnecting
    if (disconnectStartTime == 0) {
      disconnectStartTime = millis();
    } else if (millis() - disconnectStartTime > DISCONNECT_REBOOT_MS) {
      Serial.println("Zigbee connection lost >30s. Rebooting node...");
      ESP.restart();
    }
  } else {
    if (disconnectStartTime != 0) {
      Serial.println("Zigbee connection restored.");
      rgbLedWrite(RGB_LED_PIN, 0, 40, 0); // Green: Connected
      disconnectStartTime = 0;
    }
  }
}

void handleZigbeeResetButton() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    unsigned long startTime = millis();
    while (digitalRead(BOOT_BUTTON_PIN) == LOW) {
      esp_task_wdt_reset();
      delay(50);
      if ((millis() - startTime) > 3000) {
        Serial.println("Factory resetting Zigbee and rebooting...");
        rgbLedWrite(RGB_LED_PIN, 40, 0, 0); // Red: Resetting
        delay(500);
        Zigbee.factoryReset();
      }
    }
  }
}

void updateZigbeeSensorData(float temp, float hum) {
  Serial.printf("Sampled -> Temp: %.2f °C | Hum: %.2f %%\n", temp, hum);
  // Updates cluster attributes; stack transmits automatically per setReporting() rules
  zbTempSensor.setTemperature(temp);
  zbTempSensor.setHumidity(hum);
}