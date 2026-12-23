/*
 * storage_map.h - Clock
 *
 * Where the services keep their data in the EEPROM. Each area starts on a page.
 */

#ifndef STORAGE_MAP_H_
#define STORAGE_MAP_H_

#include "at24c32.h"

#define STORAGE_SETTINGS_ADDRESS    0U
#define STORAGE_SETTINGS_SIZE       AT24C32_PAGE_SIZE

#define STORAGE_HISTORY_ADDRESS     (STORAGE_SETTINGS_ADDRESS + STORAGE_SETTINGS_SIZE)
#define STORAGE_HISTORY_SIZE        (31U * AT24C32_PAGE_SIZE)

_Static_assert(STORAGE_HISTORY_ADDRESS + STORAGE_HISTORY_SIZE <= AT24C32_SIZE,
               "the areas must fit in the EEPROM");

#endif /* STORAGE_MAP_H_ */
