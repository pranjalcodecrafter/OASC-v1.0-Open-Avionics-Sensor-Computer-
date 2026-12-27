# Design decisions
| Decision | Reason |
|---|---|
| STM32F411RET6 | LQFP64 with one VCAP pin (4.7 uF) and enough SPI, I2C and UART |
| IMU on SPI, barometer on I2C | The IMU samples faster; the barometer is slow and needs only two wires |
| AP2112K linear regulator | Simple. At an estimated (unmeasured) 100 mA it dissipates about 0.17 W |
| Two 5.1k CC resistors | Lets a USB-C source detect the board and supply 5 V |
| PTC and TVS on VBUS | Overcurrent and transient protection |
| Status LED on PB0 | PC13 has very limited drive current |
| Internal 16 MHz clock | No crystal needed for UART at 115200 |
| PB2 pulled down | BOOT1 must be low for the ST system bootloader |
| 10k pull-up on BMI270 CS | Holds chip select high while the MCU is in reset |
| No vias under the BMI270 | Keeps the area under the sensor clear |

PCB rules: 0.20 mm signal, 0.35 mm power, 0.15 mm clearance, 0.6/0.3 mm vias. Confirm these against your manufacturer.
