// temp_sensor.h
#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

void initTempSensor();
bool readSensorWithRetry(float &temp, float &hum);

#endif