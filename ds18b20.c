#include "ds18b20.h"
#include "mxc_device.h"
#include "gpio.h"
#include "mxc_delay.h"
#include <stdio.h>

// Pin definition - DS18B20 connected to P0_24
#define DS18B20_PORT    MXC_GPIO0
#define DS18B20_PIN     MXC_GPIO_PIN_24

// Private function declarations
static void set_pin_output(void);
static void set_pin_input(void);
static void onewire_write_bit(uint8_t bit);
static uint8_t onewire_read_bit(void);
static void onewire_write_byte(uint8_t byte);
static uint8_t onewire_read_byte(void);

// Helper functions to switch pin direction
static void set_pin_output(void) {
    mxc_gpio_cfg_t gpio_cfg;
    gpio_cfg.port = DS18B20_PORT;
    gpio_cfg.mask = DS18B20_PIN;
    gpio_cfg.pad = MXC_GPIO_PAD_NONE;
    gpio_cfg.func = MXC_GPIO_FUNC_OUT;
    gpio_cfg.vssel = MXC_GPIO_VSSEL_VDDIOH;
    gpio_cfg.drvstr = MXC_GPIO_DRVSTR_0;
    MXC_GPIO_Config(&gpio_cfg);
}

static void set_pin_input(void) {
    mxc_gpio_cfg_t gpio_cfg;
    gpio_cfg.port = DS18B20_PORT;
    gpio_cfg.mask = DS18B20_PIN;
    gpio_cfg.pad = MXC_GPIO_PAD_NONE;
    gpio_cfg.func = MXC_GPIO_FUNC_IN;
    gpio_cfg.vssel = MXC_GPIO_VSSEL_VDDIOH;
    gpio_cfg.drvstr = MXC_GPIO_DRVSTR_0;
    MXC_GPIO_Config(&gpio_cfg);
}

/**
 * @brief Initialize the DS18B20 GPIO pin
 */
void ds18b20_init(void) {
    mxc_gpio_cfg_t gpio_cfg;

    gpio_cfg.port = DS18B20_PORT;
    gpio_cfg.mask = DS18B20_PIN;
    gpio_cfg.pad = MXC_GPIO_PAD_NONE;  // External pullup on PCB
    gpio_cfg.func = MXC_GPIO_FUNC_OUT;
    gpio_cfg.vssel = MXC_GPIO_VSSEL_VDDIOH;  // CRITICAL: Use 3.3V for 1-Wire compatibility
    gpio_cfg.drvstr = MXC_GPIO_DRVSTR_0;

    MXC_GPIO_Config(&gpio_cfg);
    MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);  // Start high

    printf("DS18B20: Initialized on P0.24 (3.3V, external pullup)\n");
}

/**
 * @brief Send reset pulse and check for presence
 * @return true if device detected, false otherwise
 */
bool ds18b20_reset(void) {
    bool presence;

    // Ensure pin is output
    set_pin_output();

    // Pull bus low for 480us (reset pulse)
    MXC_GPIO_OutClr(DS18B20_PORT, DS18B20_PIN);
    MXC_Delay(MXC_DELAY_USEC(480));

    // Release bus and switch to input to read presence pulse
    MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);
    set_pin_input();
    MXC_Delay(MXC_DELAY_USEC(70));  // Wait for presence pulse

    // Check for presence (device pulls line low)
    presence = (MXC_GPIO_InGet(DS18B20_PORT, DS18B20_PIN) == 0);

    // Wait for presence pulse to finish
    MXC_Delay(MXC_DELAY_USEC(410));

    // Switch back to output
    set_pin_output();
    MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);

    return presence;
}

/**
 * @brief Write a single bit to the 1-Wire bus
 * @param bit The bit value to write (0 or 1)
 */
static void onewire_write_bit(uint8_t bit) {
    set_pin_output();

    if (bit) {
        // Write '1' bit: short low pulse
        MXC_GPIO_OutClr(DS18B20_PORT, DS18B20_PIN);
        MXC_Delay(MXC_DELAY_USEC(6));
        MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);
        MXC_Delay(MXC_DELAY_USEC(64));
    } else {
        // Write '0' bit: long low pulse
        MXC_GPIO_OutClr(DS18B20_PORT, DS18B20_PIN);
        MXC_Delay(MXC_DELAY_USEC(60));
        MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);
        MXC_Delay(MXC_DELAY_USEC(10));
    }
}

/**
 * @brief Read a single bit from the 1-Wire bus
 * @return The bit value read (0 or 1)
 */
static uint8_t onewire_read_bit(void) {
    uint8_t bit;

    // Ensure output mode
    set_pin_output();

    // Pull bus low briefly (initiate read slot)
    MXC_GPIO_OutClr(DS18B20_PORT, DS18B20_PIN);
    MXC_Delay(MXC_DELAY_USEC(3));

    // Release bus and switch to input
    MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);
    set_pin_input();
    MXC_Delay(MXC_DELAY_USEC(10));

    // Sample the bus
    bit = (MXC_GPIO_InGet(DS18B20_PORT, DS18B20_PIN) != 0) ? 1 : 0;

    // Wait for end of time slot
    MXC_Delay(MXC_DELAY_USEC(53));

    // Switch back to output
    set_pin_output();
    MXC_GPIO_OutSet(DS18B20_PORT, DS18B20_PIN);

    return bit;
}

/**
 * @brief Write a byte to the 1-Wire bus
 * @param byte The byte to write
 */
static void onewire_write_byte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        onewire_write_bit(byte & 0x01);
        byte >>= 1;
    }
}

/**
 * @brief Read a byte from the 1-Wire bus
 * @return The byte read
 */
static uint8_t onewire_read_byte(void) {
    uint8_t byte = 0;
    
    for (int i = 0; i < 8; i++) {
        byte >>= 1;
        if (onewire_read_bit()) {
            byte |= 0x80;
        }
    }
    
    return byte;
}

/**
 * @brief Read temperature from DS18B20
 * @return Temperature in degrees Celsius, or -999.0 on error
 */
float ds18b20_read_temperature(void) {
    uint8_t data[9];
    int16_t raw_temp;
    
    // Send reset and check for device presence
    if (!ds18b20_reset()) {
        printf("DS18B20: No device detected\n");
        return -999.0;
    }
    
    // Skip ROM (use when only one device on bus)
    onewire_write_byte(OW_SKIP_ROM);
    
    // Start temperature conversion
    onewire_write_byte(DS18B20_CONVERT_T);
    
    // Wait for conversion to complete (750ms for 12-bit resolution)
    MXC_Delay(750000);
    
    // Send reset again
    if (!ds18b20_reset()) {
        printf("DS18B20: Device lost during conversion\n");
        return -999.0;
    }
    
    // Skip ROM
    onewire_write_byte(OW_SKIP_ROM);
    
    // Read scratchpad (9 bytes)
    onewire_write_byte(DS18B20_READ_SCRATCHPAD);
    
    for (int i = 0; i < 9; i++) {
        data[i] = onewire_read_byte();
    }
    
    // Calculate temperature from first 2 bytes
    raw_temp = (data[1] << 8) | data[0];
    
    // Convert to Celsius (each bit = 0.0625°C)
    return (float)raw_temp / 16.0;
}

/**
 * @brief Read the 64-bit ROM code from DS18B20
 * @param rom Pointer to 8-byte array to store ROM code
 * @return true if successful, false otherwise
 */
bool ds18b20_read_rom(uint8_t *rom) {
    if (!ds18b20_reset()) {
        return false;
    }
    
    onewire_write_byte(OW_READ_ROM);
    
    for (int i = 0; i < 8; i++) {
        rom[i] = onewire_read_byte();
    }
    
    return true;
}