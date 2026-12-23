/*
 * settings_service.h - Clock
 *
 * User settings. Kept in the EEPROM, so they survive a power-off.
 */

#ifndef SETTINGS_SERVICE_H_
#define SETTINGS_SERVICE_H_

#include <stdbool.h>
#include <stdint.h>
#include "at24c32.h"

typedef enum {
    PRESSURE_UNIT_HPA,
    PRESSURE_UNIT_MMHG,
} PressureUnit;

typedef struct {
    bool enabled;
    uint8_t hours;
    uint8_t minutes;
} AlarmSettings;

typedef struct {
    PressureUnit pressureUnit;
    uint16_t altitude;          // meters, 0: the pressure is shown as measured
    AlarmSettings alarm;
} Settings;

// Loads the settings. An empty or damaged storage gives the default ones.
// Without this call the settings work, but are lost at power-off.
// storage: static, shared with the other services.
// Returns false if the storage did not answer
bool SettingsService_Init(At24c32 *storage);

// Returns false if the storage did not answer, the settings are then left unchanged
bool SettingsService_Save(const Settings *settings);

// Never NULL
const Settings *SettingsService_Get(void);

#endif /* SETTINGS_SERVICE_H_ */
