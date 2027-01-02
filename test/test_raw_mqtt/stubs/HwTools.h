/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native shim, only what RawMqttHandler uses.
 */
#ifndef _TEST_HWTOOLS_H
#define _TEST_HWTOOLS_H

#include <Arduino.h>

struct TempSensorData {
    uint8_t address[8];
    float lastRead;
    float lastValidRead;
    bool changed;
};

class HwTools {
public:
    float getVcc() { return 3.2; }
    int getWifiRssi() { return -44; }
    float getTemperature() { return -127; }
    uint8_t getTempSensorCount() { return 0; }
    TempSensorData* getTempSensorData(uint8_t) { return NULL; }
};

#endif
