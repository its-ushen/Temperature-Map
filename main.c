#include <stdio.h>
#include <stdint.h>
#include "mxc_device.h"
#include "led.h"
#include "pb.h"
#include "board.h"
#include "mxc_delay.h"
#include "owm.h"
#include "gpio.h"
#include "ds18b20.h"

int main(void) {
    float temperature;
    uint8_t rom[8];

    printf("\n\n*** DS18B20 Temperature Sensor Example ***\n");

    ds18b20_init();

    printf("DS18B20 initialized on P0_24\n");

    if (ds18b20_read_rom(rom)) {
        printf("ROM Code: ");
        for (int i = 0; i < 8; i++) {
            printf("%02X ", rom[i]);
        }
        printf("\n");
    }

    while (1) {
        // Read temperature
        temperature = ds18b20_read_temperature();
        
        if (temperature != -999.0) {
            printf("Temperature: %.2f°C\n", temperature);
        } else {
            printf("Error reading temperature\n");
        }
        
        // Wait 2 seconds before next reading
        MXC_Delay(2000000);
    }
}
