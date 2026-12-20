// zigbee_manager.h
#ifndef ZIGBEE_MANAGER_H
#define ZIGBEE_MANAGER_H

void initZigbee();
void handleZigbeeResetButton();
void maintainZigbeeConnection();
void updateZigbeeSensorData(float temp, float hum);

#endif