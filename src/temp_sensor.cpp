// temp_sensor.cpp
#include <Arduino.h>
#include <DHT.h>
#include "temp_sensor.h"

#define DHT_PIN 4
#define DHT_TYPE DHT21     // AM2301
#define MAX_RETRIES 3
#define MAX_CONSECUTIVE_FAULTS 5

DHT dht(DHT_PIN, DHT_TYPE);
static uint8_t consecutiveFaults = 0;

void initTempSensor() {
  dht.begin();
}

bool readSensorWithRetry(float &temp, float &hum) {
  for (uint8_t attempt = 1; attempt <= MAX_RETRIES; attempt++) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    // Validate readings are numbers and within physical sensor limits
    if (!isnan(t) && !isnan(h) && t >= -40.0f && t <= 80.0f && h >= 0.0f && h <= 100.0f) {
      temp = t;
      hum = h;
      consecutiveFaults = 0;
      return true;
    }
    delay(250); // Brief pause before retry (AM2301 requires >=2s between full cycles, 250ms ok for bus settle)
  }

  consecutiveFaults++;
  Serial.printf("Sensor Fault: Failed to read AM2301 (%d/%d consecutive faults)\n",
                consecutiveFaults, MAX_CONSECUTIVE_FAULTS);

  if (consecutiveFaults >= MAX_CONSECUTIVE_FAULTS) {
    Serial.println("Critical Sensor Fault: Re-initializing DHT bus...");
    dht.begin();
  }
  return false;
}