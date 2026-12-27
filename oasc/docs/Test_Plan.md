# Review checklist (before ordering)
- [ ] Run ERC in the KiCad GUI (KiCad 7 has no command-line ERC). Power-driver warnings are likely; add PWR_FLAG on VBUS_5V and GND.
- [ ] Print 1:1 and compare U2 and U3 lands and pin 1 with the Bosch drawings. U3 geometry comes from Adafruit's open BMP390 board (CC BY-SA), not measured from Bosch's figure.
- [ ] Check J1 overhang and every part number and stock.
- [ ] Review routing by eye, especially power and the area around U2 and U3 (it was autorouted).
- [ ] View the Gerbers in a viewer and the board in the 3D viewer.

## Test plan
1. Inspect for bridges (U1, U2, U3).
2. Unpowered: check 3V3-GND and 5V-GND are not shorted.
3. Power from a supply limited to 100 mA; confirm 3V3 is 3.2 to 3.4 V.
4. Connect ST-Link; read the chip ID; flash (`make flash`).
5. UART at 115200 8N1: expect BMI270 OK, BMP390 OK.
6. Board flat: ACC_Z near 9.8. Still: gyro near 0. Lift 1 m: altitude rises about 1 m (noisy).

Assembly: U2 and U3 are leadless packages and need stencil plus hot plate or reflow (no vapor phase for U3). Keep flux and liquid out of the U3 vent.

## Datasheets
STM32F411RE (st.com), BMI270 and BMP390 (bosch-sensortec.com), AP2112K (diodes.com).
