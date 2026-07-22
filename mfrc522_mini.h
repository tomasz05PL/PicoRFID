#ifndef MFRC522_MINI_H
#define MFRC522_MINI_H

#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/spi.h"

// MFRC522 commands
typedef enum {
    PCD_Idle = 0x00,
    PCD_Mem = 0x01,
    PCD_GenerateRandomID = 0x02,
    PCD_CalcCRC = 0x03,
    PCD_Transmit = 0x04,
    PCD_NoCmdChange = 0x07,
    PCD_Receive = 0x08,
    PCD_Transceive = 0x0C,
    PCD_MFAuthent = 0x0E,
    PCD_SoftReset = 0x0F
} PCD_Command;

// MRFC522 registers
typedef enum {
    // Page 0 registers - command and status
    MFRC522_CommandReg = 0x01,
    MFRC522_ComIEnReg = 0x02,
    MFRC522_DivIEnReg = 0x03,
    MFRC522_CommIrqReg = 0x04,
    MFRC522_DivIrqReg = 0x05,
    MFRC522_ErrorReg = 0x06,
    MFRC522_Status1Reg = 0x07,
    MFRC522_Status2Reg = 0x08,
    MFRC522_FIFODataReg = 0x09,
    MFRC522_FIFOLevelReg = 0x0A,
    MFRC522_WaterLevelReg = 0x0B,
    MFRC522_ControlReg = 0x0C,
    MFRC522_BitFramingReg = 0x0D,
    MFRC522_CollReg = 0x0E,
    
    // Page 1 registers - command
    MFRC522_ModeReg = 0x11,
    MFRC522_TxModeReg = 0x12,
    MFRC522_RxModeReg = 0x13,
    MFRC522_TxControlReg = 0x14,
    MFRC522_TxASKReg = 0x15,
    MFRC522_TxSelReg = 0x16,
    MFRC522_RxSelReg = 0x17,
    MFRC522_RxThresholdReg = 0x18,
    MFRC522_DemodReg = 0x19,
    MFRC522_MfTxReg = 0x1C,
    MFRC522_MfRxReg = 0x1D,
    MFRC522_SerialSpeedReg = 0x1F,

    // Page 2 registers - CFG
    MFRC522_CRCResultMSBReg = 0x21,
    MFRC522_CRCResultLSBReg = 0x22,
    MFRC522_ModWidthReg = 0x24,
    MFRC522_RFCfgReg = 0x26,
    MFRC522_GsNReg = 0x27,
    MFRC522_CWGsPReg = 0x28,
    MFRC522_ModGsPReg = 0x29,
    MFRC522_TModeReg = 0x2A,
    MFRC522_TPrescalerReg = 0x2B,
    MFRC522_TReloadMSBReg = 0x2C,
    MFRC522_TReloadLSBReg = 0x2D,
    MFRC522_TCounterValMSBReg = 0x2E,
    MFRC522_TCounterValLSBReg = 0x2F,

    // Page 3 registers - TestRegisters
    MFRC522_TestSel1Reg = 0x31,
    MFRC522_TestSel2Reg = 0x32,
    MFRC522_TestPinEnReg = 0x33,
    MFRC522_TestPinValueReg = 0x34,
    MFRC522_TestBusReg = 0x35,
    MFRC522_AutoTestReg = 0x36,
    MFRC522_VersionReg = 0x37,
    MFRC522_AnalogTestReg = 0x38,
    MFRC522_TestDAC1Reg = 0x39,
    MFRC522_TestDAC2Reg = 0x3A,
    MFRC522_TestADCReg = 0x3B
} MFRC522_Reg;

typedef struct {
    uint8_t rst_pin;
    uint8_t miso_pin;
    uint8_t mosi_pin;
    uint8_t sck_pin;
    uint8_t cs_pin;
    spi_inst_t* spi_port;
} MFRC522_inst;

typedef enum {
    STATUS_OK = 0,
    STATUS_ERROR = 1,
    STATUS_COLLISION = 2,
    STATUS_TIMEOUT = 3,
    STATUS_NO_ROOM = 4
} MFRC522_Status;

// Creates MFRC522 instance and initializes the pins for SPI transmission
MFRC522_inst mfrc522_mini_init(uint8_t rst_pin, uint8_t miso_pin, uint8_t mosi_pin, uint8_t sck_pin, uint8_t cs_pin, spi_inst_t* spi_port, uint baudrate);

// Low-level read/write registers
uint8_t mfrc522_mini_read_reg(MFRC522_Reg reg, const MFRC522_inst* mfrc522);
void mfrc522_mini_write_reg(MFRC522_Reg reg, uint8_t value, const MFRC522_inst* mfrc522);

// Helpers
static inline void mfrc522_mini_send_pcd_command(PCD_Command comm, const MFRC522_inst* mfrc522) {
    mfrc522_mini_write_reg(MFRC522_CommandReg, comm, mfrc522);
}

static inline void mfrc522_mini_flush_FIFO(const MFRC522_inst* mfrc522) {
    mfrc522_mini_write_reg(MFRC522_FIFOLevelReg, 0x80, mfrc522);
}

static inline void mfrc522_mini_clear_interrupts(const MFRC522_inst* mfrc522) {
    mfrc522_mini_write_reg(MFRC522_CommIrqReg, 0x7F, mfrc522);
}

MFRC522_Status PICC_RequestA(uint8_t* bufferATQA, const MFRC522_inst* mfrc522);

#endif