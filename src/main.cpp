#include <Arduino.h>
#include <esp_task_wdt.h>
#include "temp_sensor.h"
#include "zigbee_manager.h"

#define WDT_TIMEOUT_SEC 15
#define SAMPLE_INTERVAL_MS 5000UL

unsigned long lastSampleTime = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting ESP32-H2 Zigbee Environmental Node...");

  // Enable hardware watchdog for automatic lockup recovery (NFR-05)
  esp_task_wdt_config_t wdt_config = {
      .timeout_ms = WDT_TIMEOUT_SEC * 1000,
      .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
      .trigger_panic = true
  };
  esp_task_wdt_init(&wdt_config);
  esp_task_wdt_add(NULL);

  initTempSensor();
  initZigbee();
}

void loop() {
  esp_task_wdt_reset();          // Feed watchdog
  handleZigbeeResetButton();     // Immediate non-blocking button check
  maintainZigbeeConnection();    // Auto-recovery if coordinator drops

  unsigned long now = millis();
  if (now - lastSampleTime >= SAMPLE_INTERVAL_MS) {
    lastSampleTime = now;

    float currentTemp = 0.0f;
    float currentHum = 0.0f;

    // Sample with fault-tolerant retry logic
    if (readSensorWithRetry(currentTemp, currentHum)) {
      updateZigbeeSensorData(currentTemp, currentHum);
    }
  }
}