# OASC v1.0: Open Avionics Sensor Computer

An STM32F411 sensor board with a 6-axis IMU and a barometer, designed in KiCad.

![Build firmware](../../actions/workflows/firmware.yml/badge.svg)

> **Educational, ground-based project. Not flight qualified. Not for use in a rocket or any vehicle.**
>
> **Status: design complete, pending review. No board has been manufactured or tested.**

![PCB top](docs/images/pcb_top.png)

## Specifications
| Item | Value |
|---|---|
| MCU | STM32F411RET6 (LQFP64), 16 MHz internal clock |
| IMU | BMI270 on SPI1 |
| Barometer | BMP390 on I2C1, address 0x76 |
| Power | USB-C 5 V, PTC fuse, TVS, AP2112K-3.3 |
| Interfaces | UART telemetry, SWD, BOOT0 jumper, reset button |
| Board | 70 x 50 mm, 2 layers, ground pour on both sides, 4 x M3 holes |

## Architecture
```mermaid
flowchart LR
 USB[USB-C 5V] --> PROT[PTC + TVS] --> LDO[AP2112K 3V3]
 LDO --> MCU[STM32F411RET6]
 LDO --> IMU[BMI270]
 LDO --> BARO[BMP390]
 IMU -- SPI1 + INT1 --> MCU
 BARO -- I2C1 --> MCU
 MCU --> UART[UART header]
 SWD[SWD header] --> MCU
```

## Repository layout
```
hardware/        KiCad project, symbols, footprint
firmware/        Bare-metal telemetry firmware and Bosch drivers
manufacturing/   Gerbers and drill (zip), BOM, placement file
docs/            Schematic PDF, DRC report, design notes, test plan
```

## Getting started
**Hardware:** open `hardware/OASC_v1.kicad_pro` in KiCad 7 or newer.

**Firmware:** install `arm-none-eabi-gcc` with newlib, and `st-flash` for flashing.
```sh
cd firmware
make          # builds oasc.bin
make flash    # ST-Link on the SWD header
```
Then open the UART header at 115200 8N1. The firmware sends acceleration (m/s²), angular rate (°/s), pressure, temperature and relative altitude 5 times a second. It has not been run on hardware.

## Schematic
[Full PDF](docs/OASC_schematic.pdf)

| Power | MCU |
|---|---|
| ![Power](docs/images/sch_power.png) | ![MCU](docs/images/sch_mcu.png) |
| **IMU** | **Barometer** |
| ![IMU](docs/images/sch_imu.png) | ![Barometer](docs/images/sch_barometer.png) |
| **Debug** | **Status** |
| ![Debug](docs/images/sch_debug.png) | ![Status](docs/images/sch_status.png) |

## Verification
| Check | Result |
|---|---|
| Netlist against intended connections | 132 of 132 match |
| PCB DRC (KiCad 7.0.11) | 0 violations, 0 unconnected ([report](docs/DRC_report.txt)) |
| Firmware compile | Builds with arm-none-eabi-gcc 13.2 |
| ERC | **Not run yet** |
| Footprints against manufacturer drawings | **Not verified yet** |
| Hardware bring-up | **Not done** |

## Documentation
- [Design decisions](docs/Design_Decisions.md)
- [Pin assignment](docs/Pin_Assignment.md)
- [Review checklist and test plan](docs/Test_Plan.md)

## Limitations and future work
- No onboard data logging; data leaves over UART only.
- No USB data; USB-C is power only.
- Traces were autorouted and need manual review.
- Possible next steps: SD or flash logging, interrupt-driven sampling, sensor calibration.

## Credits and licensing
The design and firmware were produced with AI assistance (Claude), and the traces were autorouted with Freerouting. Third-party material and licenses are listed in [LICENSE.md](LICENSE.md).
