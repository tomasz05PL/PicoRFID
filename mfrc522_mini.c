#include "mfrc522_mini.h"

MFRC522_inst mfrc522_mini_init(uint8_t rst_pin, uint8_t miso_pin, uint8_t mosi_pin, uint8_t sck_pin, uint8_t cs_pin, spi_inst_t* spi_port, uint baudrate) {
    MFRC522_inst instance = {
        .rst_pin = rst_pin,
        .miso_pin = miso_pin,
        .mosi_pin = mosi_pin,
        .sck_pin = sck_pin,
        .cs_pin = cs_pin,
        .spi_port = spi_port
    };
    
    spi_init(spi_port, baudrate);

    // Set MISO, MOSI and SCK pins to SPI function
    gpio_set_function(miso_pin, GPIO_FUNC_SPI);
    gpio_set_function(mosi_pin, GPIO_FUNC_SPI);
    gpio_set_function(sck_pin, GPIO_FUNC_SPI);

    // init CS pin and disable communication 
    gpio_init(cs_pin);
    gpio_set_dir(cs_pin, GPIO_OUT);
    gpio_put(cs_pin, 1);

    // init RST pin
    gpio_init(rst_pin);
    gpio_set_dir(rst_pin, GPIO_OUT);

    // Restart the MFRC522 reader to default register values
    gpio_put(rst_pin, 0);
    sleep_ms(50);
    gpio_put(rst_pin, 1);
    sleep_ms(50);

    // init TX pins
    uint8_t current_state = mfrc522_mini_read_reg(MFRC522_TxControlReg, &instance);

    uint8_t desired_state = current_state | 0x03; // 0x03 = 0000 0011 - setting only bit 0 and 1 to logical 1
    mfrc522_mini_write_reg(MFRC522_TxControlReg, desired_state, &instance);

    // force ASK 100 modulation
    mfrc522_mini_write_reg(MFRC522_TxASKReg, 0x40, &instance);
    
    // SET TIMERS
    // Prescaler - 3390 = 0x0D3E => Timer frequency - 2000 Hz 
    // Reload - 50 = 0x0032 => 25 ms for card response

    // set timer to autostart and set 4 MSB bits of prescaler to 0xD
    mfrc522_mini_write_reg(MFRC522_TModeReg, 0x8D, &instance);

    // set 8 LSB bits of prescaler to 0x3E
    mfrc522_mini_write_reg(MFRC522_TPrescalerReg, 0x3E, &instance);

    // set reload to 0x0032
    mfrc522_mini_write_reg(MFRC522_TReloadMSBReg, 0x00, &instance);
    mfrc522_mini_write_reg(MFRC522_TReloadLSBReg, 0x32, &instance);

    return instance;
}

uint8_t mfrc522_mini_read_reg(MFRC522_Reg reg, const MFRC522_inst* mfrc522) {
    uint8_t address_byte = (reg << 1) | 0x80; // MSB bit has to be set to 1 to READ (0x80 = 1000 0000)
    uint8_t dummy = 0x00;
    uint8_t reg_value;

    gpio_put(mfrc522->cs_pin, 0); // 0 on CS PIN "wakes up" the MFRC522 module
    sleep_us(10); // 10us time to give electronics time to "wake up"

    spi_write_blocking(mfrc522->spi_port, &address_byte, 1); // Sending desired register address

    spi_write_read_blocking(mfrc522->spi_port, &dummy, &reg_value, 1); // Based on documentation

    gpio_put(mfrc522->cs_pin, 1);
    sleep_us(10);

    return reg_value;
}

void mfrc522_mini_write_reg(MFRC522_Reg reg, uint8_t value, const MFRC522_inst* mfrc522) {
    uint8_t address_byte = (reg << 1) & 0x7E; // MSB bit has to be set to 0 to WRITE (0x7E = 0111 1110)

    uint8_t data[2] = {address_byte, value};

    gpio_put(mfrc522->cs_pin, 0);
    sleep_us(10);

    spi_write_blocking(mfrc522->spi_port, data, 2);

    gpio_put(mfrc522->cs_pin, 1);
    sleep_us(10);
}

MFRC522_Status PICC_RequestA(uint8_t* bufferATQA, const MFRC522_inst* mfrc522) {
    // Set processor to Idle
    mfrc522_mini_send_pcd_command(PCD_Idle, mfrc522);

    // Clear interrupts and FIFO
    mfrc522_mini_flush_FIFO(mfrc522);
    mfrc522_mini_clear_interrupts(mfrc522);

    // Write REQA command (0x26 according to ISO 14443) to FIFO
    mfrc522_mini_write_reg(MFRC522_FIFODataReg, 0x26, mfrc522);

    // Prepare Transceive command 
    mfrc522_mini_send_pcd_command(PCD_Transceive, mfrc522);

    // REQA command consists of 7 bits - we have to fill in BitFramingReg
    // MSB set to 1 means StartSends and runs the Transmit (or Transceive) command written to CommandReg
    // Bits 0 to 2 mean how many bits should be sent from the last byte (0 means all bytes)
    mfrc522_mini_write_reg(MFRC522_BitFramingReg, 0x87, mfrc522); // 0x87 = 10000111

    // Start waiting for the answer
    uint8_t interrupt;
    MFRC522_Status status = STATUS_ERROR;
    while(true) {
        interrupt = mfrc522_mini_read_reg(MFRC522_CommIrqReg, mfrc522);
        if(interrupt & 0x01) {
            status = STATUS_TIMEOUT;
            break;
        }

        if(interrupt & 0x20) {
            uint8_t error = mfrc522_mini_read_reg(MFRC522_ErrorReg, mfrc522);
            
            if (error & 0x13) {
                status = STATUS_ERROR;
            } 
            else if (error & 0x08) {
                status = STATUS_COLLISION;
            } 
            else {
                status = STATUS_OK;
            }
            break;
        }

        if(interrupt & 0x02) {
            uint8_t error = mfrc522_mini_read_reg(MFRC522_ErrorReg, mfrc522);
            if(error & 0x08) {
                status = STATUS_COLLISION;
                break;
            }
            status = STATUS_ERROR;
            break;
        }
    }

    if (status == STATUS_OK && bufferATQA != NULL) {
        bufferATQA[0] = mfrc522_mini_read_reg(MFRC522_FIFODataReg, mfrc522);
        bufferATQA[1] = mfrc522_mini_read_reg(MFRC522_FIFODataReg, mfrc522);
    }

    return status;
}