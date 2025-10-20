#include "SPI_shijij.h"
#include "hc32_ll_spi.h"
#include "userdefine.h"
#include "JBD13VGA.h"


/* unlock/lock peripheral */
#define EXAMPLE_PERIPH_WE               (LL_PERIPH_GPIO | LL_PERIPH_EFM | LL_PERIPH_FCG | \
                                         LL_PERIPH_PWC_CLK_RMU | LL_PERIPH_SRAM)
#define EXAMPLE_PERIPH_WP               (LL_PERIPH_EFM | LL_PERIPH_FCG | LL_PERIPH_SRAM)

/* Configuration for Example */
#define EXAMPLE_SPI_MASTER_SLAVE        (SPI_MASTER)
#define EXAMPLE_SPI_BUF_LEN             (128UL)
#define SPI_COMM_TIMEOUT_VAL            (0x20000000UL)

/* SPI definition */
#define SPI_UNIT                        (CM_SPI1)
#define SPI_CLK                         (FCG1_PERIPH_SPI1)
#define SPI_TX_IRQ_SRC                  (INT_SRC_SPI1_SPTI)
#define SPI_TX_IRQ_NUM                  (INT006_IRQn)
#define SPI_RX_IRQ_SRC                  (INT_SRC_SPI1_SPRI)
#define SPI_RX_IRQ_NUM                  (INT007_IRQn)

/* SS = PA7(右侧)，PA0(左侧) */
#define SPI_SS_PORT                     (GPIO_PORT_A)
#define SPI_SS_PIN                      (GPIO_PIN_07)
#define SPI_SS_FUNC                     (GPIO_FUNC_42)
/* SCK = PA8 */
#define SPI_SCK_PORT                    (GPIO_PORT_B)
#define SPI_SCK_PIN                     (GPIO_PIN_00)
#define SPI_SCK_FUNC                    (GPIO_FUNC_43)
/* MOSI = PB0 */
#define SPI_MOSI_PORT                   (GPIO_PORT_A)
#define SPI_MOSI_PIN                    (GPIO_PIN_06)
#define SPI_MOSI_FUNC                   (GPIO_FUNC_40)
/* MISO = PC5 */
#define SPI_MISO_PORT                   (GPIO_PORT_A)
#define SPI_MISO_PIN                    (GPIO_PIN_05)
#define SPI_MISO_FUNC                   (GPIO_FUNC_41)


/* SPI SR reg*/
#define SPI_SR_TX_EMPTY_BIT       (1<<5)
#define SPI_SR_RX_NOT_EMPTY_BIT   (1<<7)

// 定义命令、地址、数据

//Write Enable（0x06）
//Write Disable（0x04）
//Read Status Register-1（0x05）
//Write Status Register-1（0x01）
//Read Status Register-2（0x35）
//Write Status Register-2（0x31）
//Read Status Register-3（0x15）
//Write Status Register-3（0x11）
//Chip Erase（0xC7/0x60）
//Manufacturer/Device ID（0x90）
//JEDEC ID（0x9F）
//Read Unique ID（0x4B）
//Page Program（0x02）
//Sector Erase(4KB)（0x20）
//Block Erase(32KB)（0x52）
//Block Erase(64KB)（0xD8）
//Read Data（0x03）
//Fast Read（0x0B）



#define SPI_WRITE_CMD   0x03      // 写命令（根据从机手册设置，如0x02）
#define SPI_TARGET_ADDR 0x200e08   // 目标地址（示例值，需替换为实际地址）

 // 定义常量
#define SPI_READ_CMD     0x03        // 假设的读命令
#define SPI_TARGET_ADDR  0x008000    // 24位目标地址
#define DUMMY_DATA       0xFF        // Dummy数据
#define DUMMY_CLOCK_LEN  1           // 8个dummy clock = 1字节
#define RX_DATA_LEN      2           // 接收有效数据长度（字节）

// 定义每次读写的块大小，可根据实际情况调整，比如设置为 256 字节
#define BLOCK_SIZE 32

static char u8TxBuf[EXAMPLE_SPI_BUF_LEN] = "SPI Master/Slave example: Communication between two boards!";
static char u8RxBuf[EXAMPLE_SPI_BUF_LEN];
static __IO uint16_t u16TxIndex = 0U, u16RxIndex = 0U;



void SPI_TransCompleteCallback(void)
{
    if (u16TxIndex < EXAMPLE_SPI_BUF_LEN) {
        SPI_WriteData(SPI_UNIT, u8TxBuf[u16TxIndex++]);
    }
}

/**
 * @brief  SPI receive complete callback.
 * @param  None
 * @retval None
 */
void SPI_ReceiveCompleteCallback(void)
{

    if (u16RxIndex < EXAMPLE_SPI_BUF_LEN) {
        u8RxBuf[u16RxIndex++] = (char)SPI_ReadData(SPI_UNIT);
    }

}


void Spi_Config(void)
{
	stc_spi_init_t stcSpiInit;
//	stc_irq_signin_config_t stcIrqSignConfig;
	stc_gpio_init_t stcGpioInit;

	(void)GPIO_StructInit(&stcGpioInit);
	stcGpioInit.u16PinDrv       = PIN_HIGH_DRV;
//	(void)GPIO_Init(SPI_SS_PORT,   SPI_SS_PIN,   &stcGpioInit);
	(void)GPIO_Init(SPI_SCK_PORT,  SPI_SCK_PIN,  &stcGpioInit);
	(void)GPIO_Init(SPI_MOSI_PORT, SPI_MOSI_PIN, &stcGpioInit);
	(void)GPIO_Init(SPI_MISO_PORT, SPI_MISO_PIN, &stcGpioInit);

	 /* Configure Port */
//	GPIO_SetFunc(SPI_SS_PORT,   SPI_SS_PIN,   SPI_SS_FUNC);
	GPIO_SetFunc(SPI_SCK_PORT,  SPI_SCK_PIN,  SPI_SCK_FUNC);
	GPIO_SetFunc(SPI_MOSI_PORT, SPI_MOSI_PIN, SPI_MOSI_FUNC);
	GPIO_SetFunc(SPI_MISO_PORT, SPI_MISO_PIN, SPI_MISO_FUNC);

	/* Configuration SPI */
	FCG_Fcg1PeriphClockCmd(SPI_CLK, ENABLE);
	SPI_StructInit(&stcSpiInit);
	stcSpiInit.u32WireMode          = SPI_4_WIRE;
	stcSpiInit.u32TransMode         = SPI_FULL_DUPLEX;
	stcSpiInit.u32MasterSlave       = EXAMPLE_SPI_MASTER_SLAVE;
	stcSpiInit.u32Parity            = SPI_PARITY_INVD;
	stcSpiInit.u32SpiMode           = SPI_MD_0;
	stcSpiInit.u32BaudRatePrescaler = SPI_BR_CLK_DIV64;
	stcSpiInit.u32DataBits          = SPI_DATA_SIZE_8BIT;//单帧有效数据长度
	stcSpiInit.u32FirstBit          = SPI_FIRST_MSB;
	stcSpiInit.u32FrameLevel        = SPI_1_FRAME;//一次连续传输的帧数量.整体帧结构，（如由几帧组成、各帧功能）
	(void)SPI_Init(SPI_UNIT, &stcSpiInit);

	SPI_Cmd(SPI_UNIT, ENABLE);

}

void JBD13_SPI_WriteData(CM_SPI_TypeDef *SPIx, uint8_t cmd,
        uint32_t addr, const uint8_t *data, uint16_t len)
{
//    DDL_ASSERT(IS_VALID_SPI_UNIT(SPIx));

	// 1. 拉低CSB，开始传输
	GPIO_ResetPins(SPI_SS_PORT,SPI_SS_PIN);			//		SPI_SS_PORT &= ~(1 << SPI_SS_PIN);

	// 2. 发送命令(1字节)
    SPI_WriteData(SPIx, cmd);	//  WRITE_REG8(SPIx->DR,cmd);
//    while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));  // 等待发送完成

    // 3. 发送地址(3字节，高位在前)
	SPI_WriteData(SPIx, (addr >> 16) & 0xFF);  // 地址高8位
//	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));

	SPI_WriteData(SPIx, (addr >> 8) & 0xFF);   // 地址中8位
//	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));

	SPI_WriteData(SPIx, addr & 0xFF);          // 地址低8位
//	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));

//	  4. 发送数据(n字节)
	for (uint16_t i = 0; i < len; i++) {
		SPI_WriteData(SPIx, data[i]);
//		while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));  // 等待当前字节发送完成
	}

	// 5. 等待最后一字节发送完成
//	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT));

	// 6. 拉高CSB，结束传输
	GPIO_SetPins(SPI_SS_PORT,SPI_SS_PIN);

}

int32_t JBD13_SPI_ReadData(CM_SPI_TypeDef *SPIx, uint8_t cmd, uint32_t addr,
		uint8_t *rxBuf, uint16_t len)
{
	uint32_t jiaonum = 0;
	 // 参数有效性检查
	if (SPIx == NULL || rxBuf == NULL || len == 0) {
		return -1; // 参数错误
	}

	uint32_t timeout; // 超时计数器

	// 1. 拉低CSB，开始传输
	GPIO_ResetPins(SPI_SS_PORT, SPI_SS_PIN);

	// 2. 发送读命令(1字节)
	SPI_WriteData(SPIx, cmd);
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN); // 异常退出时拉高CSB
			return -2; // 超时错误
		}
	}

	 // 3. 发送地址(3字节，高位在前)
	SPI_WriteData(SPIx, (addr >> 16) & 0xFF);  // 地址高8位
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
			return -2;
		}
	}

	SPI_WriteData(SPIx, (addr >> 8) & 0xFF);   // 地址中8位
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
			return -2;
		}
	}

	SPI_WriteData(SPIx, addr & 0xFF);          // 地址低8位
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
			return -2;
		}
	}

	// 4. 发送dummy数据（根据时序调整长度）
	SPI_WriteData(SPIx, 0xFF);
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
			return -2;
		}
	}
	(void)SPI_ReadData(SPIx); // 丢弃dummy数据

	// 5. 读取数据(n字节)
	for (uint16_t i = 0; i < len; i++) {
		SPI_WriteData(SPIx, 0xFF); // 发送dummy产生时钟
		timeout = 0xFFFF;
		while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
			if (--timeout == 0) {
				GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
				return -2;
			}
		}

		timeout = 0xFFFF;
		while (!(SPIx->SR & SPI_SR_RX_NOT_EMPTY_BIT)) {
		    if (--timeout == 0) {
		        GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
		        return -2;
		    }
		}

		jiaonum = SPI_ReadData(SPIx);
		rxBuf[i] = (uint8_t)jiaonum;
	}

	// 6. 等待所有操作完成
	timeout = 0xFFFF;
	while (!(SPIx->SR & SPI_SR_TX_EMPTY_BIT)) {
		if (--timeout == 0) {
			GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);
			return -2;
		}
	}

	// 7. 拉高CSB，结束传输
	GPIO_SetPins(SPI_SS_PORT, SPI_SS_PIN);

	return 0; // 成功

}


void shijij_test(void)
{

}


void spi_single_transaction(void)
{
	//测试配置写入
	 uint16_t data = 0xFFFFFFFF;
	 uint8_t rx_buf[4];
	 uint8_t tx_packets[8];
	 uint8_t tx_packets1[4];
	 uint32_t numm = 0;
	 int32_t ret ;

//	 tx_packets[0] = (uint8_t)(SPI_WRITE_CMD);                      // 第31~24位：8位命令
//	 tx_packets[1] = (uint8_t)((SPI_TARGET_ADDR >> 16) & 0xFF);     // 第23~16位：地址高8位
//	 tx_packets[2] = (uint8_t)((SPI_TARGET_ADDR >> 8) & 0xFF);      // 第15~8位：地址中8位
//	 tx_packets[3] = (uint8_t)(SPI_TARGET_ADDR & 0xFF);             // 第7~0位：地址低8位
//	 tx_packets[4] = (uint8_t)(data & 0xFF);        				             // 第7~0位：地址低8位
//	 tx_packets[5] = (uint8_t)((data >> 8) & 0xFF);
//	 tx_packets[6] = (uint8_t)((data >> 16) & 0xFF);
//	 tx_packets[7] = (uint8_t)((data >> 24) & 0xFF);

	 tx_packets1[0] = (uint8_t)(SPI_READ_CMD);                      // 第31~24位：8位命令
	 tx_packets1[1] = (uint8_t)((SPI_TARGET_ADDR >> 16) & 0xFF);     // 第23~16位：地址高8位
	 tx_packets1[2] = (uint8_t)((SPI_TARGET_ADDR >> 8) & 0xFF);      // 第15~8位：地址中8位
	 tx_packets1[3] = (uint8_t)(SPI_TARGET_ADDR & 0xFF);


//	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_07);
//
//     (void)SPI_TransReceive(SPI_UNIT, tx_packets, rx_buf, 12, SPI_COMM_TIMEOUT_VAL);
//
//     GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);
//
//     numm = (((uint32_t)rx_buf[0] << 24) | ((uint32_t)rx_buf[1] << 16) |
//     			((uint32_t)rx_buf[2] << 8) | rx_buf[3]);


//	 ret = SPI_Trans(SPI_UNIT,tx_packets,8,0xFF);


//	 /* 向某地址读数据 */
	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_07);
	  ret = SPI_Trans(SPI_UNIT,tx_packets1,4,0xFF);
	  ret = SPI_Receive(SPI_UNIT,rx_buf,4,0xFF);
	 GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);

	  numm = (((uint32_t)rx_buf[0] << 24) | ((uint32_t)rx_buf[1] << 16) |
			((uint32_t)rx_buf[2] << 8) | rx_buf[3]);

//	 numm = SPI_TxRx(SPI_UNIT,tx_packets1,rx_buf,4,0xFF); 	//测试函数使用

}

uint32_t ReadFlash(uint32_t addr)
{
	//测试配置写入
	 uint16_t data = 0xFFFFFFFF;
	 uint8_t rx_buf[4];
	 uint8_t tx_packets1[4];
	 uint32_t numm = 0;
	 int32_t ret = 0;

	 tx_packets1[0] = (uint8_t)(SPI_READ_CMD);                      // 第31~24位：8位命令
	 tx_packets1[1] = (uint8_t)((addr >> 16) & 0xFF);     // 第23~16位：地址高8位
	 tx_packets1[2] = (uint8_t)((addr >> 8) & 0xFF);      // 第15~8位：地址中8位
	 tx_packets1[3] = (uint8_t)(addr & 0xFF);


	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_07);
	 ret = SPI_Trans(SPI_UNIT,tx_packets1,4,0xFF);
	 ret = SPI_Receive(SPI_UNIT,rx_buf,4,0xFF);
	 GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);

	  numm = (((uint32_t)rx_buf[0] << 24) | ((uint32_t)rx_buf[1] << 16) |
			((uint32_t)rx_buf[2] << 8) | rx_buf[3]);
//	 numm = (((uint32_t)rx_buf[1] << 24) | ((uint32_t)rx_buf[0] << 16) |
//	 		((uint32_t)rx_buf[3] << 8) | rx_buf[2]);
//	  numm = (((uint32_t)rx_buf[3] << 24) | ((uint32_t)rx_buf[2] << 16) |
//			((uint32_t)rx_buf[1] << 8) | rx_buf[0]);
//	  numm = (((uint32_t)rx_buf[2] << 24) | ((uint32_t)rx_buf[3] << 16) |
//			((uint32_t)rx_buf[0] << 8) | rx_buf[1]);
	  return numm;
}

uint32_t ReadFlash_CS_R(uint32_t addr)
{
	//测试配置写入
	 uint16_t data = 0xFFFFFFFF;
	 uint8_t rx_buf[4];
	 uint8_t tx_packets1[4];
	 uint32_t numm = 0;
	 int32_t ret = 0;

	 tx_packets1[0] = (uint8_t)(SPI_READ_CMD);                      // 第31~24位：8位命令
	 tx_packets1[1] = (uint8_t)((addr >> 16) & 0xFF);     // 第23~16位：地址高8位
	 tx_packets1[2] = (uint8_t)((addr >> 8) & 0xFF);      // 第15~8位：地址中8位
	 tx_packets1[3] = (uint8_t)(addr & 0xFF);


	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_00);
	 ret = SPI_Trans(SPI_UNIT,tx_packets1,4,0xFF);
	 ret = SPI_Receive(SPI_UNIT,rx_buf,4,0xFF);
	 GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_00);

	  numm = (((uint32_t)rx_buf[0] << 24) | ((uint32_t)rx_buf[1] << 16) |
			((uint32_t)rx_buf[2] << 8) | rx_buf[3]);
//	 numm = (((uint32_t)rx_buf[1] << 24) | ((uint32_t)rx_buf[0] << 16) |
//	 		((uint32_t)rx_buf[3] << 8) | rx_buf[2]);
//	  numm = (((uint32_t)rx_buf[3] << 24) | ((uint32_t)rx_buf[2] << 16) |
//			((uint32_t)rx_buf[1] << 8) | rx_buf[0]);
//	  numm = (((uint32_t)rx_buf[2] << 24) | ((uint32_t)rx_buf[3] << 16) |
//			((uint32_t)rx_buf[0] << 8) | rx_buf[1]);
	  return numm;
}

uint8_t u8Gam[256];



static void ReadGamDataCommon(uint8_t* pBuf, uint32_t addr, uint32_t len, uint32_t cs_pin) {
    uint8_t tx_packets[4] = {
        (uint8_t)(SPI_READ_CMD),
        (uint8_t)((addr >> 16) & 0xFF),
        (uint8_t)((addr >> 8) & 0xFF),
        (uint8_t)(addr & 0xFF)
    };
    int32_t ret;

    GPIO_ResetPins(GPIO_PORT_A, cs_pin);       // 拉低CS引脚
    ret = SPI_Trans(SPI_UNIT, tx_packets, 4, 0xFF);  // 发送命令和地址
    ret = SPI_Receive(SPI_UNIT, pBuf, len, 0xFF);    // 接收数据

//    (void)BSP_W25QXX_Write(SPI_FLASH_ADDR, m_au8WriteData, SPI_FLASH_DATA_SIZE);
//	(void)BSP_W25QXX_Read(addr, pBuf, len);

    GPIO_SetPins(GPIO_PORT_A, cs_pin);         // 拉高CS引脚
}

void ReadGamData(uint8_t* pBuf,uint32_t addr, uint32_t len)
{
	 uint8_t tx_packets1[4];
	 uint32_t numm = 0;
	 int32_t ret = 0;

	 tx_packets1[0] = (uint8_t)(SPI_READ_CMD);                      // 第31~24位：8位命令
	 tx_packets1[1] = (uint8_t)((addr >> 16) & 0xFF);     // 第23~16位：地址高8位
	 tx_packets1[2] = (uint8_t)((addr >> 8) & 0xFF);      // 第15~8位：地址中8位
	 tx_packets1[3] = (uint8_t)(addr & 0xFF);

	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_07);
	 ret = SPI_Trans(SPI_UNIT,tx_packets1,4,BSP_SPI_TIMEOUT);//
	 ret = SPI_Receive(SPI_UNIT,pBuf,len,BSP_SPI_TIMEOUT);
	 GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);

//	 BSP_W25QXX_Read
}

void ReadGamData2(uint8_t* pBuf,uint32_t addr, uint32_t len)
{
	 uint8_t rx_buf[4];
	 uint8_t tx_packets1[4];
	 uint32_t numm = 0;
	 int32_t ret = 0;

	 tx_packets1[0] = (uint8_t)(SPI_READ_CMD);                      // 第31~24位：8位命令
	 tx_packets1[1] = (uint8_t)((addr >> 16) & 0xFF);     // 第23~16位：地址高8位
	 tx_packets1[2] = (uint8_t)((addr >> 8) & 0xFF);      // 第15~8位：地址中8位
	 tx_packets1[3] = (uint8_t)(addr & 0xFF);

	 GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_00);
	 ret = SPI_Trans(SPI_UNIT,tx_packets1,4,BSP_SPI_TIMEOUT);
	 ret = SPI_Receive(SPI_UNIT,pBuf,len,BSP_SPI_TIMEOUT);
	 GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_00);

}






//void InitCfgCommn(uint8_t panel,uint32_t cs_pin)
//{
//	uint8_t u8CfgData[64] ={0};
//	uint32_t otheraddr;
//	uint32_t addr;
//	uint32_t detaddr;
//	uint32_t Gama_addr[3] = {0x00000,0x080000,0x100000};
//	uint32_t Demura_addr[3] = {0x08000,0x88000,0x108000};
//	uint32_t datasize[2] = {0x1000,0x32000};
//	uint32_t value;
//	uint32_t i,j,k = 0;
//	uint16_t value2,value3;
//	uint32_t errcnt = 0;
//	U32 u32SigleLen = 32;
//
//	for (k = 0; k < 2; k++)
//	{
//		if (k == 0)
//		{
//			addr = Gama_addr[panel];
//			detaddr = 0x250000;
//		}
//		else
//		{
//			addr = Demura_addr[panel];
//			detaddr = 0x210000;
//		}
//
//
//		for (i = 0; i < datasize[k]/u32SigleLen; i++)
//		{
//			ReadGamDataCommon(u8CfgData,addr,u32SigleLen,cs_pin);
//			JBD13_WriteRegBuf(detaddr,u8CfgData,u32SigleLen);
//			addr += u32SigleLen;
//			detaddr += u32SigleLen;
//
//		}
//	}
//}

extern void JBD13_WriteReg(uint32_t RegAddr, uint32_t data);
void InitCfg(uint8_t panel)
{
	uint8_t u8CfgData[256+3] ={0};//加地址
	uint32_t otheraddr;
	uint32_t addr;
	uint32_t detaddr;
	uint32_t Gama_addr[3] = {0x00000,0x080000,0x100000};
	uint32_t Demura_addr[3] = {0x08000,0x88000,0x108000};
	uint32_t datasize[2] = {0x1000,0x32000};
	uint32_t value;
	uint32_t i,j,k = 0;
	uint16_t value2,value3;
	uint32_t errcnt = 0;
	U32 u32SigleLen = 256;


	uint32_t u32Tick = 0;
	uint32_t u32Tick1 = 0;
	uint32_t u32Tick2 = 0;

	for (k = 0; k < 2; k++)
	{
		if (k == 0)
		{
			addr = Gama_addr[panel];
			detaddr = 0x250000;
		}
		else
		{
			addr = Demura_addr[panel];
			detaddr = 0x210000;
		}


		for (i = 0; i < datasize[k]/u32SigleLen; i++)
		{
			//每次读256字节
			//value = ReadFlash(addr);
			u8CfgData[0] = (detaddr >> 16) & 0xFF;  // 地址高8位
			u8CfgData[1] = (detaddr >> 8) & 0xFF;   // 地址中8位
			u8CfgData[2] = detaddr & 0xFF;          // 地址低8位

			u32Tick =   SysTimer_GetCurMs();
			ReadGamData(&u8CfgData[3],addr,u32SigleLen);
			u32Tick1 =  SysTimer_GetCurMs();
//			ReadGamDataCommon(u8CfgData,addr,u32SigleLen,cs_pin);
			JBD13_WriteRegBuf(u8CfgData, u32SigleLen);
			u32Tick2 =  SysTimer_GetCurMs();
//			value2 = JBD13_ReadReg(detaddr);
//			value3 = JBD13_ReadReg(detaddr+2);

			addr += u32SigleLen;
			detaddr += u32SigleLen;

//			for (j = 0; j < 0x100/4; j++)
//			{
////				value2 = 0;
////				value2 |= (value & 0xFF) << 16;
////				value2 |= ((value >> 8) & 0xFF) << 24;
////				value2 |= ((value >> 16) & 0xFF);
////				value2 |= ((value >> 24) & 0xFF) << 8;
//				JBD13_WriteRegBuf(detaddr, value);
//				value2 = JBD13_ReadReg(detaddr);
//				value3 = JBD13_ReadReg(detaddr+2);
//				if (value2 != (value&0xffff) || value3 != ((value >> 16 )&0xffff))
//				{
//					errcnt++;
//				}
//				addr += 4;
//				detaddr += 4;
//			}
		}
	}

	// otheraddr = 0x78000+panel*0x80000;
	// value = ReadFlash(otheraddr);
	// JBD13_WriteReg_16(0x200C20, value);
	// JBD13_WriteReg_16(0x200C22, value);

	// otheraddr+=4;
	// value = ReadFlash(otheraddr);
	// JBD13_WriteReg_16(0x20020e, value);

	// otheraddr+=4;
	// value = ReadFlash(otheraddr);
	// JBD13_WriteReg_16(0x200C26, value);
	// JBD13_WriteReg_16(0x200C28, value);
}
uint8_t u8CfgTestFlagData[2][4] ={0};
uint32_t TestFlashAddr = 0x00000;
void Test_GetFLash()//获取flash某个地址的值
{
	ReadGamData(&u8CfgTestFlagData[0][0],TestFlashAddr,4);
	ReadGamData2(&u8CfgTestFlagData[1][0],TestFlashAddr,4);
}
extern void JBD13_WriteReg_16(U32 RegAddr, U16 data);
void InitCfg_CS_R(uint8_t panel)
{
	uint8_t u8CfgData[256+3];
	uint32_t otheraddr;
	uint32_t addr;
	uint32_t detaddr;
	uint32_t Gama_addr[3] = {0x00000,0x080000,0x100000};
	uint32_t Demura_addr[3] = {0x08000,0x88000,0x108000};
	uint32_t datasize[2] = {0x1000,0x32000};
	uint32_t value;
	uint32_t i,j,k;
	uint16_t value2,value3;
	uint32_t value4,value5;
	uint32_t errcnt = 0;
	uint32_t errcnt1 = 0;
	U32 u32SigleLen = 256;

//	JBD13_WriteReg_16(0x200200,0x0102);
	for (k = 0; k < 2; k++)
	{
		if (k == 0)
		{
			addr = Gama_addr[panel];
			detaddr = 0x250000;
		}
		else
		{
			addr = Demura_addr[panel];
			detaddr = 0x210000;
		}

		for (i = 0; i < datasize[k]/u32SigleLen; i++)
		{
//			if(detaddr == 0x241690)
//			{
//				errcnt1++;
//			}
			u8CfgData[0] = (detaddr >> 16) & 0xFF;  // 地址高8位
			u8CfgData[1] = (detaddr >> 8) & 0xFF;   // 地址中8位
			u8CfgData[2] = detaddr & 0xFF;          // 地址低8位

			ReadGamData2(&u8CfgData[3],addr,u32SigleLen);
//			value5 = u8CfgData[0];
//			value5 |= u8CfgData[1] << 8;
//			value5 |= u8CfgData[2] << 16;
//			value5 |= u8CfgData[3] << 24;
			JBD13_WriteRegBuf(u8CfgData, u32SigleLen);
//			JBD13_WriteRegBuf2(detaddr,u8CfgData,u32SigleLen);

//			value2 = JBD13_ReadReg(detaddr);
//			value3 = JBD13_ReadReg(detaddr+2);
//			value4 = value2| value3 <<16;
//			if (value4 != value5)
//			{
//				errcnt++;
//			}

			addr += u32SigleLen;
			detaddr += u32SigleLen;
//			//每次读256字节
//			for (j = 0; j < 0x100/4; j++)
//			{
//				value = ReadFlash_CS_R(addr);
////				value2 = 0;
////				value2 |= (value & 0xFF) << 16;
////				value2 |= ((value >> 8) & 0xFF) << 24;
////				value2 |= ((value >> 16) & 0xFF);
////				value2 |= ((value >> 24) & 0xFF) << 8;
//				JBD13_WriteReg(detaddr, value);
//				value2 = JBD13_ReadReg(detaddr);
//				value3 = JBD13_ReadReg(detaddr+2);
//				if (value2 != (value&0xffff) || value3 != ((value >> 16 )&0xffff))
//				{
//					errcnt++;
//				}
//				addr += 4;
//				detaddr += 4;
//			}
		}
	}

}
