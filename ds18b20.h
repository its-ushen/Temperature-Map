#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>
#include <stdbool.h>
// DS18B20 ROM Commands
#define OW_SKIP_ROM         0xCC
#define OW_READ_ROM         0x33
#define OW_MATCH_ROM        0x55
#define OW_SEARCH_ROM       0xF0

// DS18B20 Function Commands
#define DS18B20_CONVERT_T        0x44  // Start temperature conversion
#define DS18B20_READ_SCRATCHPAD  0xBE  // Read 9 bytes from scratchpad
#define DS18B20_WRITE_SCRATCHPAD 0x4E  // Write 3 bytes to scratchpad
#define DS18B20_COPY_SCRATCHPAD  0x48  // Copy scratchpad to EEPROM
#define DS18B20_RECALL_E2        0xB8  // Recall EEPROM to scratchpad
#define DS18B20_READ_POWER       0xB4  // Read power supply mode

// Function declarations
void ds18b20_init(void);
bool ds18b20_reset(void);
float ds18b20_read_temperature(void);
bool ds18b20_read_rom(uint8_t *rom);

#endif // DS18B20_H