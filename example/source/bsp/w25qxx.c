//#include "w25qxx.h"
//#include "spi.h"
//#include "ddl.h"
//#include "gpio.h"
//#include "reset.h"




//// ==================================================
// 功能说明
//// ==================================================
//static void App_GpioInit(void)
//{
//    stc_gpio_cfg_t GpioInitStruct;
//    DDL_ZERO_STRUCT(GpioInitStruct);

//    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

// 功能说明
//    GpioInitStruct.enDrv = GpioDrvH;
//    GpioInitStruct.enDir = GpioDirOut;
//    Gpio_Init(SPI1_CS_PORT, SPI1_CS_PIN, &GpioInitStruct);
// 功能说明

// 功能说明
//    GpioInitStruct.enDir = GpioDirOut;
//    Gpio_Init(SPI1_SCK_PORT, SPI1_SCK_PIN, &GpioInitStruct);
//    Gpio_SetAfMode(SPI1_SCK_PORT, SPI1_SCK_PIN, GpioAf1);

//    Gpio_Init(SPI1_MOSI_PORT, SPI1_MOSI_PIN, &GpioInitStruct);
//    Gpio_SetAfMode(SPI1_MOSI_PORT, SPI1_MOSI_PIN, GpioAf1);

// 功能说明
//    GpioInitStruct.enDir = GpioDirIn;
//    Gpio_Init(SPI1_MISO_PORT, SPI1_MISO_PIN, &GpioInitStruct);
//    Gpio_SetAfMode(SPI1_MISO_PORT, SPI1_MISO_PIN, GpioAf1);
//}

//// ==================================================
// 功能说明
//// ==================================================
//static void App_SPIInit(void)
//{
//    Sysctrl_SetPeripheralGate(SysctrlPeripheralSpi1, TRUE);

//    Reset_RstPeripheral0(ResetMskSpi1);
//    stc_spi_cfg_t SpiInitStruct;
//	SpiInitStruct.enSpiMode = SpiMskMaster;
//	SpiInitStruct.enPclkDiv = SpiClkMskDiv32;
//	SpiInitStruct.enCPHA = SpiMskCphasecond;    // CPHA = 0
//	SpiInitStruct.enCPOL = SpiMskcpolhigh;      // CPOL = 0

//    Spi_Init(M0P_SPI1, &SpiInitStruct);
////	
//}

//// ==================================================
// 功能说明
//// ==================================================
//static uint8_t W25QXX_SPI_RW(uint8_t data)
//{
//    return Spi_RWByte(M0P_SPI1, data);
//}

//// ==================================================
// 功能说明
//// ==================================================
//static void W25QXX_WaitBusy(void)
//{
//    uint8_t status;
//    do {
//        W25Q_CS_LOW();
//        W25QXX_SPI_RW(W25QXX_CMD_READ_SR1);
//        status = W25QXX_SPI_RW(0xFF);
//        W25Q_CS_HIGH();
// 功能说明
//}

//// ==================================================
// 功能说明
//// ==================================================
//static void W25QXX_WriteEnable(void)
//{
//    W25Q_CS_LOW();
//    W25QXX_SPI_RW(W25QXX_CMD_WRITE_ENABLE);
//    W25Q_CS_HIGH();
//}

//// ==================================================
// 功能说明
//// ==================================================

//uint32_t W25Q128_ReadID(void)
//{
//    uint8_t id_buf[3];
//    uint32_t id;

// 功能说明
// 功能说明

// 功能说明
// 功能说明
// 功能说明

// 功能说明

//    id = (id_buf[0] << 16) | (id_buf[1] << 8) | id_buf[2];
// 功能说明
//}


//// ==================================================
// 功能说明
//// ==================================================
//void W25QXX_Read(uint32_t addr, uint8_t *pBuf, uint16_t len)
//{
//    W25Q_CS_LOW();
//    W25QXX_SPI_RW(W25QXX_CMD_READ_DATA);
//    W25QXX_SPI_RW((addr >> 16) & 0xFF);
//    W25QXX_SPI_RW((addr >> 8) & 0xFF);
//    W25QXX_SPI_RW(addr & 0xFF);
//    for(uint16_t i=0; i<len; i++)
//    {
//        pBuf[i] = W25QXX_SPI_RW(0xFF);
//    }
//    W25Q_CS_HIGH();
//}

//// ==================================================
// 功能说明
//// ==================================================
//void W25QXX_WritePage(uint32_t addr, uint8_t *pBuf, uint16_t len)
//{
//    if(len > FLASH_PAGE_SIZE) len = FLASH_PAGE_SIZE;

//    W25QXX_WriteEnable();
//    W25Q_CS_LOW();
//    W25QXX_SPI_RW(W25QXX_CMD_PAGE_PROGRAM);
//    W25QXX_SPI_RW((addr >> 16) & 0xFF);
//    W25QXX_SPI_RW((addr >> 8) & 0xFF);
//    W25QXX_SPI_RW(addr & 0xFF);
//    for(uint16_t i=0; i<len; i++)
//    {
//        W25QXX_SPI_RW(pBuf[i]);
//    }
//    W25Q_CS_HIGH();
//  W25QXX_WaitBusy();
//}

//// ==================================================
// 功能说明
//// ==================================================
//void W25QXX_EraseSector(uint32_t addr)
//{
//    addr = addr / FLASH_SECTOR_SIZE * FLASH_SECTOR_SIZE;
//    W25QXX_WriteEnable();
//    W25Q_CS_LOW();
//    W25QXX_SPI_RW(W25QXX_CMD_SECTOR_ERASE);
//    W25QXX_SPI_RW((addr >> 16) & 0xFF);
//    W25QXX_SPI_RW((addr >> 8) & 0xFF);
//    W25QXX_SPI_RW(addr & 0xFF);
//    W25Q_CS_HIGH();
//   W25QXX_WaitBusy();
//}

//// ==================================================
// 功能说明
//// ==================================================
//void W25QXX_Init(void)
//{
//    App_GpioInit();
//    App_SPIInit();
//   W25QXX_WaitBusy();
//}







// 功能说明
////////////?
////////////?
/* w25qxx.c */
#include "w25qxx.h"
#include "spi.h"
#include "ddl.h"
#include "gpio.h"
#include "reset.h"


#define W25QXX_CMD_READ_ID 0x9F // 功能说明

/**
 *******************************************************************************
 * 功能说明
 ******************************************************************************/
static void App_GpioInit(void)
{
    stc_gpio_cfg_t GpioInitStruct;
    DDL_ZERO_STRUCT(GpioInitStruct);

    Sysctrl_SetPeripheralGate(SysctrlPeripheralGpio, TRUE);

    GpioInitStruct.enDrv = GpioDrvH;
    GpioInitStruct.enDir = GpioDirOut;

    // CS
    Gpio_Init(SPI1_CS_PORT, SPI1_CS_PIN, &GpioInitStruct);
    Gpio_SetAfMode(SPI1_CS_PORT, SPI1_CS_PIN, GpioAf1);

    // SCK
    Gpio_Init(SPI1_SCK_PORT, SPI1_SCK_PIN, &GpioInitStruct);
    Gpio_SetAfMode(SPI1_SCK_PORT, SPI1_SCK_PIN, GpioAf1);

    // MOSI
    Gpio_Init(SPI1_MOSI_PORT, SPI1_MOSI_PIN, &GpioInitStruct);
    Gpio_SetAfMode(SPI1_MOSI_PORT, SPI1_MOSI_PIN, GpioAf1);

    // MISO
    GpioInitStruct.enDir = GpioDirIn;
    Gpio_Init(SPI1_MISO_PORT, SPI1_MISO_PIN, &GpioInitStruct);
    Gpio_SetAfMode(SPI1_MISO_PORT, SPI1_MISO_PIN, GpioAf1);
}

/**
 *******************************************************************************
 * 功能说明
 ******************************************************************************/
static void App_SPIInit(void)
{
    

    Sysctrl_SetPeripheralGate(SysctrlPeripheralSpi1, TRUE);

    Reset_RstPeripheral0(ResetMskSpi1);
    stc_spi_cfg_t SpiInitStruct;
	SpiInitStruct.enSpiMode = SpiMskMaster;
	SpiInitStruct.enPclkDiv = SpiClkMskDiv32;
//	SpiInitStruct.enCPHA = SpiMskCphasecond;    // CPHA = 0
//	SpiInitStruct.enCPOL = SpiMskcpolhigh;      // CPOL = 0
SpiInitStruct.enCPHA = SpiMskCphafirst;  // CPHA=0
SpiInitStruct.enCPOL = SpiMskcpollow;    // CPOL=0

    Spi_Init(M0P_SPI1, &SpiInitStruct);
	



}
// SPI flag polling timeout to avoid deadlock when peripheral is abnormal.
#define SPI_WAIT_TIMEOUT 200000u

uint8_t SPI_FLASH_SendByte(M0P_SPI_TypeDef* SPIx, uint8_t byte)
{
    uint32_t timeout;

    // Wait TX empty
    timeout = SPI_WAIT_TIMEOUT;
    while(FALSE == SPIx->STAT_f.TXE)
    {
        if (timeout-- == 0u)
            return 0xFFu;
    }

    // Write one byte
    SPIx->DATA = byte;

    // Wait RX not empty
    timeout = SPI_WAIT_TIMEOUT;
    while(FALSE == SPIx->STAT_f.RXNE)
    {
        if (timeout-- == 0u)
            return 0xFFu;
    }

    // Read received byte
    return (uint8_t)SPIx->DATA;
}

/**
 *******************************************************************************
 * 功能说明
 ******************************************************************************/







uint32_t W25QXX_ReadID(void)
{
    uint32_t Temp = 0;
    uint8_t Temp0 = 0, Temp1 = 0, Temp2 = 0;

//     W25Q_CS_LOW();
	 Spi_SetCS(M0P_SPI1, FALSE);
    // 功能说明
       
   
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_READ_ID);
    Temp0 = Spi_RWByte(M0P_SPI1, 0XFF);
    Temp1 = Spi_RWByte(M0P_SPI1, 0XFF);
    Temp2 = Spi_RWByte(M0P_SPI1, 0XFF);
	 // 功能说明
//	 W25Q_CS_HIGH();
   Spi_SetCS(M0P_SPI1, TRUE);
	
   Temp = (Temp0 << 16) | (Temp1 << 8) | Temp2;
    
	
	
	
    return Temp;
}

/**
 *******************************************************************************
 * 功能说明
 ******************************************************************************/
void W25QXX_Init(void)
{
    App_GpioInit();
    App_SPIInit();
}

void W25QXX_WriteEnable(void)
{
    Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_WRITE_ENABLE);
     Spi_SetCS(M0P_SPI1, TRUE);
}

uint8_t W25QXX_ReadSR(void)
{
    uint8_t status = 0;
     Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_READ_STATUS_REG1);
    status = Spi_RWByte(M0P_SPI1, 0xFF);
     Spi_SetCS(M0P_SPI1, TRUE);
    return status;
}

uint8_t W25QXX_WaitBusy(void)
{
    uint32_t timeout = 2000000u;
    while ((W25QXX_ReadSR() & 0x01u) != 0u)
    {
        if (--timeout == 0u)
            return 0u;
    }
    return 1u;
}

void W25QXX_EraseSector(uint32_t addr)
{
    W25QXX_WriteEnable(); // 功能说明
    if (!W25QXX_WaitBusy()) return;

    Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_SECTOR_ERASE);
    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
    Spi_RWByte(M0P_SPI1, addr & 0xFF);
     Spi_SetCS(M0P_SPI1, TRUE);

    if (!W25QXX_WaitBusy()) return; // 功能说明
}

void W25QXX_EraseChip(void)
{
    W25QXX_WriteEnable();
    if (!W25QXX_WaitBusy()) return;

    Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_CHIP_ERASE);
     Spi_SetCS(M0P_SPI1, TRUE);

    if (!W25QXX_WaitBusy()) return;
}
void W25QXX_WritePage(uint8_t* buf, uint32_t addr, uint16_t len)
{
    uint16_t i;
    if(len > 256) len = 256; // 功能说明

    W25QXX_WriteEnable();

     Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_PAGE_PROGRAM);
    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
    Spi_RWByte(M0P_SPI1, addr & 0xFF);
    for(i=0; i<len; i++)
    {
        Spi_RWByte(M0P_SPI1, buf[i]);
    }
     Spi_SetCS(M0P_SPI1, TRUE);

    if (!W25QXX_WaitBusy()) return;
}

void W25QXX_Write(uint8_t* buf, uint32_t addr, uint32_t len)
{
    uint32_t page_remain;

    while(len > 0)
    {
        page_remain = 256 - (addr % 256);
        if(len <= page_remain) page_remain = len;

        W25QXX_WritePage(buf, addr, page_remain);

        buf  += page_remain;
        addr += page_remain;
        len  -= page_remain;
    }
}
void W25QXX_Read(uint8_t* buf, uint32_t addr, uint32_t len)
{
    uint32_t i;

     Spi_SetCS(M0P_SPI1, FALSE);
    Spi_RWByte(M0P_SPI1, W25QXX_CMD_READ_DATA);
    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
    Spi_RWByte(M0P_SPI1, addr & 0xFF);
    for(i=0; i<len; i++)
    {
        buf[i] = Spi_RWByte(M0P_SPI1, 0xFF);
    }
     Spi_SetCS(M0P_SPI1, TRUE);
}



///**
// *******************************************************************************
// 功能说明
// ******************************************************************************/
//void W25QXX_Read(uint8_t *buf, uint32_t addr, uint32_t len)
//{
//     Spi_SetCS(M0P_SPI1, FALSE);
//	 Spi_SetCS(M0P_SPI1, FALSE);
// 功能说明
//    Spi_RWByte(M0P_SPI1, 0x03); // Read Data
//    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
//    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
//    Spi_RWByte(M0P_SPI1, addr & 0xFF);

//    while (len--) *buf++ = Spi_RWByte(M0P_SPI1, 0xFF);

//    W25Q_CS_HIGH();
//	  Spi_SetCS(M0P_SPI1, TRUE);
//}

///**
// *******************************************************************************
// 功能说明
// ******************************************************************************/
//void W25QXX_Write(uint8_t *buf, uint32_t addr, uint32_t len)
//{
// 功能说明

//    W25Q_CS_LOW();
//	 Spi_SetCS(M0P_SPI1, FALSE);
// 功能说明
//    Spi_RWByte(M0P_SPI1, 0x06); // Write Enable
//    W25Q_CS_HIGH();
//	  Spi_SetCS(M0P_SPI1, TRUE);

//    W25Q_CS_LOW();
//	 Spi_SetCS(M0P_SPI1, FALSE);
// 功能说明
//    Spi_RWByte(M0P_SPI1, 0x02); // Page Program
//    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
//    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
//    Spi_RWByte(M0P_SPI1, addr & 0xFF);

//    while (len--) Spi_RWByte(M0P_SPI1, *buf++);

//    W25Q_CS_HIGH();
//	  Spi_SetCS(M0P_SPI1, TRUE);
//}

///**
// *******************************************************************************
// 功能说明
// ******************************************************************************/
//void W25QXX_Erase_Sector(uint32_t addr)
//{
//    W25Q_CS_LOW();
//	 Spi_SetCS(M0P_SPI1, FALSE);
// 功能说明
//    Spi_RWByte(M0P_SPI1, 0x06); // Write Enable
//    W25Q_CS_HIGH();
//    Spi_SetCS(M0P_SPI1, TRUE);
//    W25Q_CS_LOW();
//	 Spi_SetCS(M0P_SPI1, FALSE);
// 功能说明
//    Spi_RWByte(M0P_SPI1, 0x20); // Sector Erase
//    Spi_RWByte(M0P_SPI1, (addr >> 16) & 0xFF);
//    Spi_RWByte(M0P_SPI1, (addr >> 8) & 0xFF);
//    Spi_RWByte(M0P_SPI1, addr & 0xFF);
//    W25Q_CS_HIGH();
//	Spi_SetCS(M0P_SPI1, TRUE);
//}

