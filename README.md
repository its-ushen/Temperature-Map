# DS18B20 Temperature Sensor Example

## Description

This project demonstrates interfacing a DS18B20 1-Wire temperature sensor with the MAX32655 microcontroller using GPIO bit-banging.

The application continuously reads temperature from the DS18B20 sensor connected to P0.24 and outputs the readings to the console UART every 2 seconds.

## Features

- Custom 1-Wire bit-banging driver (no hardware OWM peripheral required)
- DS18B20 temperature sensor support
- Reads ROM code on startup
- Continuous temperature monitoring
- Uses external 4.7kΩ pullup resistor on PCB

## Hardware Requirements

### MAX32655 Board
- ISE custom board (or MAX32655EVKIT with modifications)
- DS18B20 temperature sensor

### Connections
- **P0.24** → DS18B20 Data pin
- **4.7kΩ pullup** → Between P0.24 and VDDIOH (3.3V)
- **DS18B20 VDD** → 3.3V or 5V (depending on sensor variant)
- **DS18B20 GND** → Ground

## Software

### Project Structure
```
.
├── main.c              # Main application
├── ds18b20.c          # DS18B20 1-Wire driver implementation
├── ds18b20.h          # DS18B20 driver header
├── Makefile           # Build configuration
├── project.mk         # Project-specific settings
└── README.md          # This file
```

### Building the Project

Universal instructions on building, flashing, and debugging this project can be found in the **[MSDK User Guide](https://analogdevicesinc.github.io/msdk/USERGUIDE/)**.

```bash
# Build
make

# Clean
make clean

# Flash to board
make flash
```

### Project-Specific Build Notes

- This project is configured for the MAX32655 with custom ISE board
- The 1-Wire driver uses GPIO bit-banging on P0.24 (not the hardware OWM peripheral)
- Requires external 4.7kΩ pullup resistor on the 1-Wire data line

## UART Console Setup

- **Baud rate**: 115200
- **Data bits**: 8
- **Parity**: None
- **Stop bits**: 1

## Expected Output

```
*** DS18B20 Temperature Sensor Example ***
DS18B20: Initialized on P0.24 (3.3V, external pullup)
DS18B20 initialized on P0_24
ROM Code: 28 XX XX XX XX XX XX XX
Temperature: 15.65°C
Temperature: 15.69°C
Temperature: 15.75°C
...
```

## Troubleshooting

If you see `DS18B20: No device detected`:
1. Check DS18B20 is connected to P0.24
2. Verify 4.7kΩ pullup resistor between P0.24 and 3.3V
3. Ensure DS18B20 has power (VDD and GND)
4. Check for loose connections
5. Verify DS18B20 is functional

## Technical Details

### 1-Wire Protocol
- **Reset pulse**: 480µs LOW
- **Presence detect**: 60-240µs after reset
- **Write 0**: 60µs LOW
- **Write 1**: 6µs LOW, then release
- **Read**: 3µs LOW, sample at 10µs

### DS18B20 Commands Used
- `0x33` - READ ROM (read 64-bit ROM code)
- `0xCC` - SKIP ROM (address all devices)
- `0x44` - CONVERT T (start temperature conversion)
- `0xBE` - READ SCRATCHPAD (read temperature data)

## License

Based on Maxim/Analog Devices SDK examples.
See individual source files for copyright and license information.
