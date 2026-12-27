/* OASC v1.0 telemetry. Bare-metal STM32F411, 16 MHz HSI (no PLL, no crystal). */
#include <stdio.h>
#include <math.h>
#include "stm32f411xe.h"
#include "bmi270.h"
#include "bmp3.h"

#define F_CPU 16000000u
static volatile uint32_t ms;
void SysTick_Handler(void) { ms++; }

static void delay_us(uint32_t us, void *p) {
    (void)p;
    uint32_t start = DWT->CYCCNT, n = us * (F_CPU / 1000000u);
    while (DWT->CYCCNT - start < n) {}
}

static void pin(GPIO_TypeDef *g, int n, int mode, int af, int od) {
    g->MODER = (g->MODER & ~(3u << 2*n)) | ((uint32_t)mode << 2*n);
    g->AFR[n/8] = (g->AFR[n/8] & ~(0xFu << 4*(n%8))) | ((uint32_t)af << 4*(n%8));
    if (od) g->OTYPER |= 1u << n;
    if (mode) g->OSPEEDR |= 2u << 2*n;
}

static void hw_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN | RCC_APB1ENR_I2C1EN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    SysTick_Config(F_CPU / 1000);

    GPIOA->BSRR = 1u << 4;                       /* CS idle high */
    pin(GPIOA, 4, 1, 0, 0);
    for (int n = 5; n <= 7; n++) pin(GPIOA, n, 2, 5, 0);   /* SPI1 */
    pin(GPIOA, 2, 2, 7, 0); pin(GPIOA, 3, 2, 7, 0);        /* USART2 */
    pin(GPIOB, 0, 1, 0, 0);                                /* LED */

    USART2->BRR = (F_CPU + 57600) / 115200;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;

    /* SPI1 master, mode 0, 4 MHz, software NSS */
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR_0 | SPI_CR1_SSM | SPI_CR1_SSI;
    SPI1->CR1 |= SPI_CR1_SPE;
}

/* Clock SCL up to 9 times to free a stuck slave, then (re)start I2C1 at 100 kHz. */
static void i2c_init(void) {
    GPIOB->BSRR = (1u << 6) | (1u << 7);
    pin(GPIOB, 6, 1, 0, 1); pin(GPIOB, 7, 1, 0, 1);
    for (int i = 0; i < 9 && !(GPIOB->IDR & (1u << 7)); i++) {
        GPIOB->BSRR = 1u << 22; delay_us(5, 0);
        GPIOB->BSRR = 1u << 6;  delay_us(5, 0);
    }
    pin(GPIOB, 6, 2, 4, 1); pin(GPIOB, 7, 2, 4, 1);
    I2C1->CR1 = I2C_CR1_SWRST; I2C1->CR1 = 0;
    I2C1->CR2 = 16; I2C1->CCR = 80; I2C1->TRISE = 17;
    I2C1->CR1 = I2C_CR1_PE;
}

int _write(int fd, char *s, int len) {
    (void)fd;
    for (int i = 0; i < len; i++) { while (!(USART2->SR & USART_SR_TXE)) {} USART2->DR = s[i]; }
    return len;
}

/* ---- SPI for BMI270 ---- */
static uint8_t spi(uint8_t v) {
    while (!(SPI1->SR & SPI_SR_TXE)) {}
    *(volatile uint8_t *)&SPI1->DR = v;
    while (!(SPI1->SR & SPI_SR_RXNE)) {}
    return (uint8_t)SPI1->DR;
}
static int8_t imu_read(uint8_t reg, uint8_t *d, uint32_t len, void *p) {
    (void)p; GPIOA->BSRR = 1u << 20; spi(reg);
    while (len--) *d++ = spi(0);
    while (SPI1->SR & SPI_SR_BSY) {}
    GPIOA->BSRR = 1u << 4; return 0;
}
static int8_t imu_write(uint8_t reg, const uint8_t *d, uint32_t len, void *p) {
    (void)p; GPIOA->BSRR = 1u << 20; spi(reg);
    while (len--) spi(*d++);
    while (SPI1->SR & SPI_SR_BSY) {}
    GPIOA->BSRR = 1u << 4; return 0;
}

/* ---- I2C for BMP390, every wait has a timeout ---- */
#define BARO_ADDR 0x76
static int wait_sr1(uint32_t flag) {
    uint32_t t = ms;
    while (!(I2C1->SR1 & flag))
        if ((I2C1->SR1 & I2C_SR1_AF) || ms - t > 10) return -1;
    return 0;
}
static int start(uint8_t addr_rw) {
    I2C1->CR1 |= I2C_CR1_START;
    if (wait_sr1(I2C_SR1_SB)) return -1;
    I2C1->DR = addr_rw;
    return wait_sr1(I2C_SR1_ADDR);
}
static int8_t baro_fail(void) { i2c_init(); return -1; }
static int8_t baro_write(uint8_t reg, const uint8_t *d, uint32_t len, void *p) {
    (void)p;
    if (start(BARO_ADDR << 1)) return baro_fail();
    (void)I2C1->SR2;
    I2C1->DR = reg;
    while (len--) { if (wait_sr1(I2C_SR1_TXE)) return baro_fail(); I2C1->DR = *d++; }
    if (wait_sr1(I2C_SR1_BTF)) return baro_fail();
    I2C1->CR1 |= I2C_CR1_STOP; return 0;
}
/* One byte per transaction keeps the F4 I2C receive sequence simple and correct. */
static int8_t baro_read1(uint8_t reg, uint8_t *d) {
    if (start(BARO_ADDR << 1)) return baro_fail();
    (void)I2C1->SR2;
    I2C1->DR = reg;
    if (wait_sr1(I2C_SR1_BTF)) return baro_fail();
    if (start((BARO_ADDR << 1) | 1)) return baro_fail();
    I2C1->CR1 &= ~I2C_CR1_ACK;
    (void)I2C1->SR2;
    I2C1->CR1 |= I2C_CR1_STOP;
    if (wait_sr1(I2C_SR1_RXNE)) return baro_fail();
    *d = (uint8_t)I2C1->DR; return 0;
}
/* Burst read with ACK, so pressure and temperature come from the same sample. */
static int8_t baro_read(uint8_t reg, uint8_t *d, uint32_t len, void *p) {
    (void)p;
    if (len < 3) {          /* avoids the F4 2-byte receive special case */
        while (len--) if (baro_read1(reg++, d++)) return -1;
        return 0;
    }
    if (start(BARO_ADDR << 1)) return baro_fail();
    (void)I2C1->SR2;
    I2C1->DR = reg;
    if (wait_sr1(I2C_SR1_BTF)) return baro_fail();
    I2C1->CR1 |= I2C_CR1_ACK;
    if (start((BARO_ADDR << 1) | 1)) return baro_fail();
    (void)I2C1->SR2;
    while (len > 3) { if (wait_sr1(I2C_SR1_RXNE)) return baro_fail(); *d++ = (uint8_t)I2C1->DR; len--; }
    if (len == 3) {
        if (wait_sr1(I2C_SR1_BTF)) return baro_fail();
        I2C1->CR1 &= ~I2C_CR1_ACK; *d++ = (uint8_t)I2C1->DR; len--;
    }
    if (wait_sr1(I2C_SR1_BTF)) return baro_fail();   /* last two bytes held */
    I2C1->CR1 |= I2C_CR1_STOP;
    *d++ = (uint8_t)I2C1->DR; *d = (uint8_t)I2C1->DR; return 0;
}

static struct bmi2_dev imu;
static struct bmp3_dev baro;
static struct bmp3_settings bset;

static int imu_setup(void) {
    static uint8_t dummy;
    imu.intf = BMI2_SPI_INTF; imu.read = imu_read; imu.write = imu_write;
    imu.delay_us = delay_us; imu.intf_ptr = &dummy; imu.read_write_len = 32;
    uint8_t sens[2] = { BMI2_ACCEL, BMI2_GYRO };
    struct bmi2_sens_config c[2] = { { .type = BMI2_ACCEL }, { .type = BMI2_GYRO } };
    int8_t r = bmi270_init(&imu);                 /* uploads the config file */
    if (r) return r;
    if ((r = bmi270_get_sensor_config(c, 2, &imu))) return r;
    c[0].cfg.acc.odr = BMI2_ACC_ODR_100HZ; c[0].cfg.acc.range = BMI2_ACC_RANGE_8G;
    c[1].cfg.gyr.odr = BMI2_GYR_ODR_100HZ; c[1].cfg.gyr.range = BMI2_GYR_RANGE_2000;
    if ((r = bmi270_set_sensor_config(c, 2, &imu))) return r;
    return bmi270_sensor_enable(sens, 2, &imu);
}
static int baro_setup(void) {
    static uint8_t dummy;
    baro.intf = BMP3_I2C_INTF; baro.read = baro_read; baro.write = baro_write;
    baro.delay_us = delay_us; baro.intf_ptr = &dummy;
    int8_t r = bmp3_init(&baro);
    if (r) return r;
    bset.press_en = BMP3_ENABLE; bset.temp_en = BMP3_ENABLE;
    bset.odr_filter.press_os = BMP3_OVERSAMPLING_8X;
    bset.odr_filter.temp_os = BMP3_NO_OVERSAMPLING;
    bset.odr_filter.odr = BMP3_ODR_25_HZ;
    bset.odr_filter.iir_filter = BMP3_IIR_FILTER_COEFF_3;
    r = bmp3_set_sensor_settings(BMP3_SEL_PRESS_EN | BMP3_SEL_TEMP_EN | BMP3_SEL_PRESS_OS |
                                 BMP3_SEL_TEMP_OS | BMP3_SEL_ODR | BMP3_SEL_IIR_FILTER, &bset, &baro);
    if (r) return r;
    bset.op_mode = BMP3_MODE_NORMAL;
    return bmp3_set_op_mode(&bset, &baro);
}

int main(void) {
    hw_init(); i2c_init();
    printf("OASC_V1 boot\r\n");
    int imu_ok = !imu_setup(), baro_ok = !baro_setup();
    printf("BMI270 %s, BMP390 %s\r\n", imu_ok ? "OK" : "FAIL", baro_ok ? "OK" : "FAIL");
    float p0 = 0;                                  /* first reading = 0 m */
    uint32_t next = ms;
    for (;;) {
        while ((int32_t)(ms - next) < 0) __WFI();
        next += 200;
        int err = !imu_ok || !baro_ok;
        printf("TIME_MS: %lu\r\n", (unsigned long)ms);
        struct bmi2_sens_data s = {0};
        if (imu_ok && !bmi2_get_sensor_data(&s, &imu)) {
            const float a = 8.0f * 9.80665f / 32768.0f, g = 2000.0f / 32768.0f;
            printf("ACC_X: %.2f\r\nACC_Y: %.2f\r\nACC_Z: %.2f\r\n", s.acc.x*a, s.acc.y*a, s.acc.z*a);
            printf("GYRO_X: %.2f\r\nGYRO_Y: %.2f\r\nGYRO_Z: %.2f\r\n", s.gyr.x*g, s.gyr.y*g, s.gyr.z*g);
        } else err = 1;
        struct bmp3_data d;
        if (baro_ok && !bmp3_get_sensor_data(BMP3_PRESS_TEMP, &d, &baro)
                && d.pressure > 30000 && d.pressure < 125000) {
            float pa = (float)d.pressure;
            if (p0 == 0) p0 = pa;
            printf("PRESSURE_PA: %.0f\r\nTEMPERATURE_C: %.1f\r\n", pa, (float)d.temperature);
            printf("ALTITUDE_M: %.1f\r\n", 44330.0f * (1.0f - powf(pa / p0, 0.1903f)));
        } else err = 1;
        printf("STATUS: %s\r\n\r\n", err ? "ERROR" : "OK");
        GPIOB->ODR ^= 1u;
    }
}
