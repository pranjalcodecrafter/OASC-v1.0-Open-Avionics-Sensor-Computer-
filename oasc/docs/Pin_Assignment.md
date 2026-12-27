# Pin assignment (STM32F411RET6)
| Function | Pin | LQFP64 |
|---|---|---|
| BMI270 INT1 | PA0 | 14 |
| UART TX / RX | PA2 / PA3 | 16 / 17 |
| BMI270 CS / SCK / MISO / MOSI | PA4 / PA5 / PA6 / PA7 | 20 to 23 |
| Status LED | PB0 | 26 |
| BOOT1 | PB2 | 28 |
| VCAP_1 | | 30 |
| SWDIO / SWCLK | PA13 / PA14 | 46 / 49 |
| BMP390 INT | PB5 | 57 |
| I2C1 SCL / SDA | PB6 / PB7 | 58 / 59 |

## Headers
| Header | Pins in order |
|---|---|
| J2 UART | GND, TX, RX, 3V3 (named from the MCU side) |
| J3 SWD | 3V3, SWDIO, SWCLK, NRST, GND |
| J4 BOOT0 | 3V3, BOOT0 |
