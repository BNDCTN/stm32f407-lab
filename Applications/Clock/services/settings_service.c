/*
 * settings_service.c - Clock
 */

#include <stddef.h>
#include "settings_service.h"
#include "crc16.h"
#include "storage_map.h"
#include "fault.h"

#define FORMAT_VERSION      2U      // change it together with StoredSettings

typedef struct {
    uint8_t version;
    uint8_t pressureUnit;
    uint16_t altitude;
    uint8_t alarmEnabled;
    uint8_t alarmHours;
    uint8_t alarmMinutes;
    uint8_t reserved;
    uint16_t checksum;              // of everything above
} StoredSettings;

_Static_assert(sizeof(StoredSettings) == 10U, "no padding: the checksum would include it");
_Static_assert(sizeof(StoredSettings) <= STORAGE_SETTINGS_SIZE, "the settings must fit their area");

static Settings current = {
    .pressureUnit = PRESSURE_UNIT_HPA,
    .altitude = 0U,
    .alarm = { .enabled = false, .hours = 7U, .minutes = 0U },
};

static At24c32 *eeprom = NULL;

static uint16_t SettingsService_Checksum(const StoredSettings *stored);

bool SettingsService_Init(At24c32 *storage)
{
    ASSERT(storage != NULL);

    eeprom = storage;

    StoredSettings stored;

    if (!At24c32_Read(eeprom, STORAGE_SETTINGS_ADDRESS, (uint8_t *)&stored, sizeof(stored))) {
        return false;
    }

    if (stored.version == FORMAT_VERSION
        && stored.checksum == SettingsService_Checksum(&stored)) {
        current.pressureUnit = (PressureUnit)stored.pressureUnit;
        current.altitude = stored.altitude;
        current.alarm.enabled = stored.alarmEnabled != 0U;
        current.alarm.hours = stored.alarmHours;
        current.alarm.minutes = stored.alarmMinutes;
    }

    return true;
}

bool SettingsService_Save(const Settings *settings)
{
    ASSERT(settings != NULL);

    if (eeprom != NULL) {
        StoredSettings stored = {
            .version = FORMAT_VERSION,
            .pressureUnit = (uint8_t)settings->pressureUnit,
            .altitude = settings->altitude,
            .alarmEnabled = settings->alarm.enabled ? 1U : 0U,
            .alarmHours = settings->alarm.hours,
            .alarmMinutes = settings->alarm.minutes,
        };

        stored.checksum = SettingsService_Checksum(&stored);

        if (!At24c32_Write(eeprom, STORAGE_SETTINGS_ADDRESS,
                           (const uint8_t *)&stored, sizeof(stored))) {
            return false;
        }
    }

    current = *settings;
    return true;
}

const Settings *SettingsService_Get(void)
{
    return &current;
}

static uint16_t SettingsService_Checksum(const StoredSettings *stored)
{
    return Crc16_Calculate(stored, offsetof(StoredSettings, checksum));
}
