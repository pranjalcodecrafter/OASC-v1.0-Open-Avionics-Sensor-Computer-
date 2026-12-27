CC=arm-none-eabi-gcc
CPU=-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
SRC=src/main.c drivers/bmi270/bmi2.c drivers/bmi270/bmi270.c drivers/bmp3/bmp3.c cmsis/system_stm32f4xx.c cmsis/startup_stm32f411xe.s
FLAGS=$(CPU) -O2 -Wall -DSTM32F411xE -Icmsis -Idrivers/bmi270 -Idrivers/bmp3 -ffunction-sections -fdata-sections
LD=-TSTM32F411RE.ld -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs -u _printf_float -lm
all:
	$(CC) $(FLAGS) $(SRC) $(LD) -o oasc.elf
	arm-none-eabi-objcopy -O binary oasc.elf oasc.bin
	arm-none-eabi-size oasc.elf
flash: all
	st-flash --reset write oasc.bin 0x08000000
