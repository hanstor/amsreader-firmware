/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native shim, only what RawMqttHandler uses.
 */
#ifndef _TEST_PRICESERVICE_H
#define _TEST_PRICESERVICE_H

#include <time.h>
#include <Arduino.h>

#define SECS_PER_HOUR 3600

// From TimeLib, which the real header includes
struct tmElements_t {
    uint8_t Second, Minute, Hour, Wday, Day, Month, Year;
};
inline void breakTime(time_t ts, tmElements_t& tm) {
    struct tm t;
    gmtime_r(&ts, &t);
    tm = { (uint8_t) t.tm_sec, (uint8_t) t.tm_min, (uint8_t) t.tm_hour, 0,
        (uint8_t) t.tm_mday, (uint8_t) (t.tm_mon + 1), (uint8_t) (t.tm_year - 70) };
}

#define PRICE_NO_VALUE -127
#define PRICE_DIRECTION_IMPORT 0x01
#define PRICE_DIRECTION_EXPORT 0x02

class PriceService {
public:
    bool hasAnyPrice() { return true; }
    float getPriceForRelativeHour(uint8_t, int8_t) { return 0.85; }
    uint8_t getResolutionInMinutes() { return 60; }
    uint8_t getCurrentPricePointIndex() { return 0; }
    uint8_t getNumberOfPointsAvailable() { return 24; }
    bool isExportPricesDifferentFromImport() { return false; }
    float getPricePoint(uint8_t, uint8_t) { return 0.85; }
};

#endif
