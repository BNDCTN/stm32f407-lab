/*
 * settings_service.c - Clock
 */

#include <stddef.h>
#include "settings_service.h"
#include "crc16.h"
#include "fault.h"

#define STORAGE_ADDRESS     0U
#define FORMAT_VERSION      1U      // change it together with StoredSettings

typedef struct {
    uint8_t version;
    uint8_t pressureUnit;
    uint16_t altitude;
    uint16_t checksum;              // of everything above
} StoredSettings;

_Static_assert(sizeof(StoredSettings) == 6U, "no padding: the checksum would include it");

static Settings current = {
    .pressureUnit = PRESSURE_UNIT_HPA,
    .altitude = 0U,
};

static At24c32 eeprom;

static uint16_t SettingsService_Checksum(const StoredSettings *stored);

bool SettingsService_Init(At24c32WriteRead writeRead, At24c32Write write)
{
    ASSERT(writeRead != NULL);
    ASSERT(write != NULL);

    At24c32_Init(&eeprom, writeRead, write);

    StoredSettings stored;

    if (!At24c32_Read(&eeprom, STORAGE_ADDRESS, (uint8_t *)&stored, sizeof(stored))) {
        return false;
    }

    if (stored.version == FORMAT_VERSION
        && stored.checksum == SettingsService_Checksum(&stored)) {
        current.pressureUnit = (PressureUnit)stored.pressureUnit;
        current.altitude = stored.altitude;
    }

    return true;
}

bool SettingsService_Save(const Settings *settings)
{
    ASSERT(settings != NULL);

    if (eeprom.write != NULL) {
        StoredSettings stored = {
            .version = FORMAT_VERSION,
            .pressureUnit = (uint8_t)settings->pressureUnit,
            .altitude = settings->altitude,
        };

        stored.checksum = SettingsService_Checksum(&stored);

        if (!At24c32_Write(&eeprom, STORAGE_ADDRESS, (const uint8_t *)&stored, sizeof(stored))) {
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
