#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

#define RED_PIN 14
#define GREEN_PIN 15
#define RST_PIN 20
#define MISO_PIN 16
#define MOSI_PIN 19
#define SCK_PIN 18
#define NSS_PIN 17
#define SPI_PORT spi0

#define VERSION_REG 0x37

uint8_t read_rc5222_reg(uint8_t reg) {
    uint8_t address_byte = (reg << 1) | 0x80;
    uint8_t reg_value;
    uint8_t dummy = 0x00;

    gpio_put(NSS_PIN, 0);
    sleep_us(10);

    spi_write_blocking(SPI_PORT, &address_byte, 1);

    spi_write_read_blocking(SPI_PORT, &dummy, &reg_value, 1);

    sleep_us(10);
    gpio_put(NSS_PIN, 1);

    return reg_value;
}

int main()
{
    stdio_init_all();

    spi_init(SPI_PORT, 1000000);

    gpio_init(RED_PIN);
    gpio_set_dir(RED_PIN, GPIO_OUT);
    gpio_put(RED_PIN, 0);

    gpio_init(GREEN_PIN);
    gpio_set_dir(GREEN_PIN, GPIO_OUT);
    gpio_put(GREEN_PIN, 0);

    gpio_set_function(MISO_PIN, GPIO_FUNC_SPI);
    gpio_set_function(MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(SCK_PIN, GPIO_FUNC_SPI);

    gpio_init(NSS_PIN);
    gpio_set_dir(NSS_PIN, GPIO_OUT);
    gpio_put(NSS_PIN, 1);

    gpio_init(RST_PIN);
    gpio_set_dir(RST_PIN, GPIO_OUT);
    gpio_put(RST_PIN, 0);
    sleep_ms(50);
    gpio_put(RST_PIN, 1);
    sleep_ms(50);

    while (true) {
        uint8_t version = read_rc5222_reg(VERSION_REG);

        if (version == 0x91) {
            printf("Wersja 1.0\n");
            gpio_put(GREEN_PIN, 1);
            gpio_put(RED_PIN, 0);
        }
        else if (version == 0x92) {
            printf("Wersja 2.0\n");
            gpio_put(GREEN_PIN, 1);
            gpio_put(RED_PIN, 0);
        }
        else if (version == 0x00 || version == 0xFF) {
            printf("Read Error\n");
            gpio_put(GREEN_PIN, 0);
            gpio_put(RED_PIN, 1);
        }
        else {
            printf("Inna wersja\n");
            gpio_put(GREEN_PIN, 1);
            gpio_put(RED_PIN, 0);
        }

        sleep_ms(1500);
    }
}
