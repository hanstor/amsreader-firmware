/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native shim, only what RawMqttHandler uses.
 */
#ifndef _TEST_ENERGYACCOUNTING_H
#define _TEST_ENERGYACCOUNTING_H

#include "AmsConfiguration.h"
#include "CapacityBudget.h"

class EnergyAccounting {
public:
    EnergyAccounting() { config.hours = 3; }
    bool isInitialized() { return true; }
    EnergyAccountingConfig* getConfig() { return &config; }
    float getUseThisHour() { return 0; }
    float getUseToday() { return 0; }
    float getUseThisMonth() { return 0; }
    float getProducedThisHour() { return 0; }
    float getProducedToday() { return 0; }
    float getProducedThisMonth() { return 0; }
    EnergyAccountingPeak getPeak(uint8_t) { return {}; }
    uint8_t getCurrentThreshold() { return 0; }
    float getMonthMax() { return 0; }
    uint32_t getSecondsLeftThisHour() { return 0; }
    float getProjectedThisHour() { return 0; }
    float getBudgetThisHour() { return 0; }
    float getHeadroom() { return 0; }
    uint8_t getCapacityStatus() { return 0; }

private:
    EnergyAccountingConfig config = {};
};

#endif
