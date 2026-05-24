//#ifndef __W25QXX_H__
//#define __W25QXX_H__

//#include "ddl.h"
//#include "gpio.h"
//#include "spi.h"

//// =============================
// 功能说明
//// =============================
//#define W25Q128_SIZE        (16*1024*1024)   // 16MB = 128Mbit
// 功能说明
// 功能说明

//// =============================
// 功能说明
//// =============================
/////< SPI1
//#define SPI1_CS_PORT      GpioPortB
//#define SPI1_CS_PIN       GpioPin12
//#define SPI1_SCK_PORT     GpioPortB
//#define SPI1_SCK_PIN      GpioPin13
//#define SPI1_MISO_PORT    GpioPortB
//#define SPI1_MISO_PIN     GpioPin14
//#define SPI1_MOSI_PORT    GpioPortB
//#define SPI1_MOSI_PIN     GpioPin15
//// =============================
// 功能说明
//// =============================


//#define W25Q_CS_LOW()    Gpio_ClrIO(GpioPortB, GpioPin12)
//#define W25Q_CS_HIGH()   Gpio_SetIO(GpioPortB, GpioPin12)

// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// 功能说明

// 功能说明
// 功能说明


//// =============================
// 功能说明
//// =============================

///**
// 功能说明
// 功能说明
// */
//void W25QXX_Init(void);

///**
// 功能说明
// 功能说明
// *         W25Q128 = 0xEF4018
// *         W25Q256 = 0xEF4019
// */
//uint32_t W25QXX_ReadID(void);

///**
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// */
//void W25QXX_Read(uint32_t addr, uint8_t *pBuf, uint16_t len);

///**
// 功能说明
// 功能说明
// 功能说明
// 功能说明
// */
//void W25QXX_WritePage(uint32_t addr, uint8_t *pBuf, uint16_t len);

///**
// 功能说明
// 功能说明
// */
//void W25QXX_EraseSector(uint32_t addr);

//#endif // __W25QXX_H__





// 功能说明
////////////?
////////////?

/* w25qxx.h */
#ifndef __W25QXX_H
#define __W25QXX_H

#include <stdint.h>


#define W25Q_CS_LOW()    Gpio_ClrIO(GpioPortB, GpioPin12)
#define W25Q_CS_HIGH()     Gpio_SetIO(GpioPortB, GpioPin12)
///< SPI1
#define SPI1_CS_PORT      GpioPortB
#define SPI1_CS_PIN       GpioPin12
#define SPI1_SCK_PORT     GpioPortB
#define SPI1_SCK_PIN      GpioPin13
#define SPI1_MISO_PORT    GpioPortB
#define SPI1_MISO_PIN     GpioPin14
#define SPI1_MOSI_PORT    GpioPortB
#define SPI1_MOSI_PIN     GpioPin15
// 功能说明
#define W25QXX_CMD_WRITE_ENABLE      0x06
#define W25QXX_CMD_WRITE_DISABLE     0x04
#define W25QXX_CMD_READ_STATUS_REG1  0x05
#define W25QXX_CMD_READ_STATUS_REG2  0x35
#define W25QXX_CMD_PAGE_PROGRAM      0x02
#define W25QXX_CMD_QUAD_PAGE_PROGRAM 0x32
#define W25QXX_CMD_READ_DATA         0x03
#define W25QXX_CMD_FAST_READ         0x0B
#define W25QXX_CMD_SECTOR_ERASE      0x20    // 4KB
#define W25QXX_CMD_BLOCK_ERASE_32K   0x52
#define W25QXX_CMD_BLOCK_ERASE_64K   0xD8
#define W25QXX_CMD_CHIP_ERASE        0xC7
#define W25QXX_CMD_READ_ID           0x9F
#define W25QXX_CMD_DEVICE_ID         0x90

void W25QXX_WriteEnable(void);
uint8_t W25QXX_ReadSR(void);
uint8_t W25QXX_WaitBusy(void);
void W25QXX_EraseSector(uint32_t addr);
void W25QXX_EraseChip(void);
void W25QXX_Write(uint8_t* buf, uint32_t addr, uint32_t len);
void W25QXX_WritePage(uint8_t* buf, uint32_t addr, uint16_t len);
void W25QXX_Read(uint8_t* buf, uint32_t addr, uint32_t len);

void W25QXX_Init(void);
void W25QXX_Read(uint8_t *buf, uint32_t addr, uint32_t len);
void W25QXX_Write(uint8_t *buf, uint32_t addr, uint32_t len);
void W25QXX_Erase_Sector(uint32_t addr);
uint32_t W25QXX_ReadID(void);
void W25QXX_Erase_Sector(uint32_t addr);
void W25QXX_Write(uint8_t *buf, uint32_t addr, uint32_t len);
void W25QXX_Read(uint8_t *buf, uint32_t addr, uint32_t len);
#endif /* __W25QXX_H */


