/*
 * JBD13VGA.c
 *
 *  Created on: 2025年3月26日
 *      Author: chaoz13
 */

#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "JBD13VGA.h"
#include "sys_timer.h"
#include "ISL97900.h"
#include "main.h"




#define BRIGHTNESS_MAX 0x1FFFU //最大亮度值
typedef unsigned int U32;
#define SPI_READ_CMD     0x03        // 假设的读命令
//定义的0-11bit掩码 H offset
#define JBD13_REG_MASK_0_11 0x00000FFF
//定义的16-27bit掩码    V offset
#define JBD13_REG_MASK_16_27 0x0FFF0000
//定义的29 bit掩码 en vo offset
#define JBD13_REG_MASK_29 0x20000000
#define SPI_UNIT                        (CM_SPI1)
//#define SIGNLE_TEST	1

static U16 su16BrightnessPercent = 0U; // 亮度百分比

static U8 su8CurAddr = JBD13_R_ADDR;
static U8 su8CurLR = JBD_LEFT; // 0: left, 1: right
static U8 su8Test = 2U;

static void JBD13_InitSingle(void);
static void JBD13_SRAM_Init(void);
static void JBD13_SetBrightness(U16 Brightness);
static void JBD13_SetBrightnessPercent(U16 BrightnessPercent);
void JBD13_WriteReg(uint32_t RegAddr, uint32_t data);
void JBD13_WriteReg_16(U32 RegAddr, U16 data);

U16 JBD13_ReadReg(U32 RegAddr);
U32 JBD13_ReadReg_32(U32 RegAddr);

static void SetCurJBD(U8 LR, U8 addr);
static void JBD13_SRAM_Init(void);
static void JBD13_InitSingle(void);
static void JBD13_WhiteBalanceSettingLoadingSOP(void);
static void JBD13_WhiteOffsetMirrorFlipLoadingSOP(void);
static void JBD13_ReadTemperatureSensorInit(void);

static void SetCurJBD(U8 LR, U8 addr)
{
    su8CurLR = LR;
    su8CurAddr = addr;
}


void JBD13_WriteReg(U32 RegAddr, U32 data)
{
//    static uint8_t tx_buf[7];
    static uint8_t tx_buf[7];
    tIIC_Chnl chnl = eIIC_IMU;

	// 拆分24位寄存器地址（RegAddr的低24位有效）
	   tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
	   tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
	   tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

	   tx_buf[3] = data & 0xFF;          // 数据最低8位（LSB）
	   tx_buf[4] = (data >> 8) & 0xFF;   // 数据次低8位
	   tx_buf[5] = (data >> 16) & 0xFF;  // 数据次高8位
	   tx_buf[6] = (data >> 24) & 0xFF;  // 数据最高8位（MSB）

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, 7); // 发送寄存器地址与数据
}

void JBD13_WriteRegBuf(U32 RegAddr, U8* data, U32 len)
{
//    static uint8_t tx_buf[7];
    static uint8_t tx_buf[67]={0};
    tIIC_Chnl chnl = eIIC_IMU;

	   tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
	   tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
	   tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

//	   tx_buf[3] = data & 0xFF;          // 数据最低8位（LSB）
//	   tx_buf[4] = (data >> 8) & 0xFF;   // 数据次低8位
//	   tx_buf[5] = (data >> 16) & 0xFF;  // 数据次高8位
//	   tx_buf[6] = (data >> 24) & 0xFF;  // 数据最高8位（MSB）

//	   memcpy(&tx_buf[4], data, len);
	   memcpy(&tx_buf[3], data, len);

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, len+3); // 发送寄存器地址与数据
}

void JBD13_WriteRegBuf2(U32 RegAddr, U8* data, U32 len)
{
//    static uint8_t tx_buf[7];
    static uint8_t tx_buf[260];
    tIIC_Chnl chnl = eIIC_IMU;

	// 拆分24位寄存器地址（RegAddr的低24位有效）
	   tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
	   tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
	   tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

//	   tx_buf[3] = data[1];          // 数据最低8位（LSB）
//	   tx_buf[4] = data[0];    // 数据次低8位
//	   tx_buf[5] = data[3];   // 数据次高8位
//	   tx_buf[6] = data[2];   // 数据最高8位（MSB）

	   tx_buf[3] = data[3];          // 数据最低8位（LSB）
	   tx_buf[4] = data[2];    // 数据次低8位
	   tx_buf[5] = data[1];   // 数据次高8位
	   tx_buf[6] = data[0];   // 数据最高8位（MSB）

//	   memcpy(&tx_buf[4], data, len);
//	   memcpy(&tx_buf[3], data, len);

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, len+3); // 发送寄存器地址与数据
}


void JBD13_WriteReg_16(U32 RegAddr, U16 data)
{
//    static uint8_t tx_buf[7];
    static uint8_t tx_buf[5];
    tIIC_Chnl chnl = eIIC_IMU;

	// 拆分24位寄存器地址（RegAddr的低24位有效）
	   tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
	   tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
	   tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

	   tx_buf[3] = data & 0xFF;          // 数据最低8位（LSB）
	   tx_buf[4] = (data >> 8) & 0xFF;   // 数据次低8位

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, 5); // 发送寄存器地址与数据
}



U16 JBD13_ReadReg(U32 RegAddr)
{
//    U32 ret = 0;
    U16 ret = 0;
    tIIC_Chnl chnl = eIIC_IMU;

    static uint8_t rx_buf[4] = {0};
    static uint8_t tx_buf[3];

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    rx_buf[0] = 0; //每次都初始化为0
    rx_buf[1] = 0; //每次都初始化为0
    rx_buf[2] = 0; //每次都初始化为0
    rx_buf[3] = 0; //每次都初始化为0

    tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
    tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
    tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, 3); //发送寄存器地址

//    IIC_Master_Receive(chnl, su8CurAddr, rx_buf, 4); //读取寄存器数据
    IIC_Master_Receive(chnl, su8CurAddr, rx_buf, 2);

//    ret = (U32)rx_buf[0] | ((U32)rx_buf[1] << 8) | ((U32)rx_buf[2] << 16) | ((U32)rx_buf[3] << 24);
    ret = (U16)rx_buf[0] | ((U16)rx_buf[1] << 8);  // 类型与数据长度匹配
    return ret;
}

U32 JBD13_ReadReg_32(U32 RegAddr)
{
//    U32 ret = 0;
    U16 ret = 0;
    tIIC_Chnl chnl = eIIC_IMU;

    static uint8_t rx_buf[4] = {0};
    static uint8_t tx_buf[3];

    if (su8CurLR == JBD_LEFT)
    {
        chnl= eIIC_RDC;
    }

    rx_buf[0] = 0; //每次都初始化为0
    rx_buf[1] = 0; //每次都初始化为0
    rx_buf[2] = 0; //每次都初始化为0
    rx_buf[3] = 0; //每次都初始化为0

    tx_buf[0] = (RegAddr >> 16) & 0xFF; // 地址高8位
    tx_buf[1] = (RegAddr >> 8) & 0xFF;  // 地址中8位
    tx_buf[2] = RegAddr & 0xFF;         // 地址低8位

    IIC_Master_Send(chnl, su8CurAddr, tx_buf, 3); //发送寄存器地址

//    IIC_Master_Receive(chnl, su8CurAddr, rx_buf, 4); //读取寄存器数据
    IIC_Master_Receive(chnl, su8CurAddr, rx_buf, 4);

    ret = (U32)rx_buf[0] | ((U32)rx_buf[1] << 8) | ((U32)rx_buf[2] << 16) | ((U32)rx_buf[3] << 24);
//    ret = (U16)rx_buf[0] | ((U16)rx_buf[1] << 8);  // 类型与数据长度匹配
    return ret;
}


//修改一个U32寄存器值
static void JBD13_ModifyRegBit(U32 RegAddr, U32 BitMask, U32 BitValue)
{
    U32 regTmp = 0U;
    regTmp = JBD13_ReadReg(RegAddr);
    regTmp &= ~BitMask; //清除原有值
    regTmp |= BitValue; //设置新值
    JBD13_WriteReg(RegAddr, regTmp);
}

//使能panel显示
static void JBD13_EnableDisplay(U8 LR, U8 addr, bool en)
{
    SetCurJBD(LR, addr);

    if (en == TRUE)
    {
        JBD13_WriteReg(0x02000030, 0x00000001); // Switch on AA 1.8V OP
        JBD13_WriteReg(0x02000030, 0x0000FF63); // Switch on AA current source
        JBD13_WriteReg(0x03030300, 0x00000000); // Switch on AA PWM CLK}
    }
    else
    {
        JBD13_WriteReg(0x02000030, 0x00000000); // Switch off AA current source
        JBD13_WriteReg(0x03030300, 0x0000FF11); // Switch off AA PWM CLK
    }
}



void JBD13_jiao_read(void)
{
	/*shijij add*/
	U32 numm = 0;
	U32 numm1 = 0;
	U32 numm2 = 0;
	U32 numm3 = 0;
	U32 numm4 = 0;
	U32 numm5 = 0;

	U32 PL_CFG = 0;
	U32 DISP_CTL = 0;
	U32 PL_SYNC = 0;
	U32 LUM_REG = 0;
	U32 SF_SHIFT = 0;
	U32 ROLL_SCAN_LINE = 0;
	U32 GLB_SCAN_VAL = 0;
	U32 IMG_XS_ADDR = 0;
	U32 IMG_XE_ADDR = 0;
	U32 IMG_YS_ADDR = 0;
	U32 IMG_YE_ADDR = 0;
	U32 IMG_OFFSET = 0;
	U32 PL_STATUS = 0;
	U32 VID_DLY_LINES = 0;
	U32 COLOR_IMG = 0;
	U32 DCS_EN = 0;
	U32 DPHY_TURN_CTRL = 0;


	SetCurJBD(JBD_LEFT, JBD13_R_ADDR);

   // THS-Settle（高速信号建立时间）THS-Settle, 150~300MHz: 0x6; 300~400 MHz: 0x8; 400~500 MHz: 0xb; 500~600 MHz: 0xe; 600~700 MHz: 0x10; 700~800 MHz: 0x12; 800~1000 MHz: 0x16;

	numm = JBD13_ReadReg(0x202000);//0x0000000e
	numm1  = JBD13_ReadReg(0x2021e0);//0x0100
	numm2  = JBD13_ReadReg(0x202128);//
	numm3  = JBD13_ReadReg(0x200100);//0x32
	numm4  = JBD13_ReadReg(0x200a00);//0xc
	numm5  = JBD13_ReadReg(0x200a02);//    JBD13_WriteReg(0x201038,0x0004a0);    // enable dphy trigger feature


	PL_CFG = JBD13_ReadReg(0x200a00);
	DISP_CTL = JBD13_ReadReg(0x200a02);//0x1
	PL_SYNC = JBD13_ReadReg(0x200a04);//0x2
	LUM_REG = JBD13_ReadReg(0x200a14);//c8
	SF_SHIFT = JBD13_ReadReg(0x200a16);
	ROLL_SCAN_LINE = JBD13_ReadReg(0x200a18);
	GLB_SCAN_VAL = JBD13_ReadReg(0x200a1a);
	IMG_XS_ADDR = JBD13_ReadReg(0x200a1c);
	IMG_XE_ADDR = JBD13_ReadReg(0x200b06);

//
//	JBD13_WriteReg(0x202000,0x0000007d);    // 启用 D-PHY（物理层接口）enable dphy
//	JBD13_WriteReg(0x2021e0,0x0000000e);    // THS-Settle（高速信号建立时间）THS-Settle, 150~300MHz: 0x6; 300~400 MHz: 0x8; 400~500 MHz: 0xb; 500~600 MHz: 0xe; 600~700 MHz: 0x10; 700~800 MHz: 0x12; 800~1000 MHz: 0x16;
//											// 1000~1200MHz: 0x1e; 1200~1400MHz: 0x23
//	JBD13_WriteReg(0x202128,0x0000003f);    // enable continuous clock mode
//	JBD13_WriteReg(0x2021f4,0x00000027);    // enable dphy trigger feature
//
//	//add 9/23
//	JBD13_WriteReg(0x201038,0x000004a0);    // enable dphy trigger feature
//
//	// panel initialization
//	JBD13_WriteReg_16(0x200100,0x0032);                  // pixel current
//	JBD13_WriteReg_16(0x200a00,0x000a);  //0a(120HZ)   0c(240HZ)            // sf bit 10 with refresh frequency 240Hz
//	JBD13_WriteReg_16(0x200a02,0x0001);                 // enable panel display
//	JBD13_WriteReg_16(0x200a04,0x0002);                 // enable panel data load
//	JBD13_WriteReg_16(0x200a14,0x100);

//	IMG_YS_ADDR = JBD13_ReadReg(0x200a20);
//	IMG_YE_ADDR = JBD13_ReadReg(0x200a22);
//	IMG_OFFSET = (U16)JBD13_ReadReg(0x200a24);
//	PL_STATUS = (U16)JBD13_ReadReg(0x200a2e);
//	VID_DLY_LINES = (U16)JBD13_ReadReg(0x200a30);
//	COLOR_IMG = (U16)JBD13_ReadReg(0x200a32);
//	DCS_EN = (U16)JBD13_ReadReg(0x200a34);
//	DPHY_TURN_CTRL = (U16)JBD13_ReadReg(0x200a36);
//	numm1 = JBD13_ReadReg(0x20100c);
//	numm2 = JBD13_ReadReg(0x200b08);
//	numm4 = JBD13_ReadReg(0x200c26);
//	numm5 = JBD13_ReadReg(0x200c28);

//	SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
//
//	SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
//
//	SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
//
//	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
//
//
//	SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
//
//	SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
//	JBD13_SRAM_Init();
//	JBD13_InitSingle();
}

void InitJBDChannels(uint8_t jbd_side, uint32_t cs_pin)
{
    // 初始化RGB三个通道
    SetCurJBD(jbd_side, JBD13_R_ADDR);
    InitCfgCommn(0, cs_pin);

    SetCurJBD(jbd_side, JBD13_G_ADDR);
    InitCfgCommn(1, cs_pin);

    SetCurJBD(jbd_side, JBD13_B_ADDR);
    InitCfgCommn(2, cs_pin);
}

uint32_t Get_Panle_Temp()
{
	//REG 0X200C24
	uint32_t temp = (uint32_t)JBD13_ReadReg_32(0x200c24);
	return temp;
}

extern void InitCfg(uint8_t panel);
extern void InitCfg_CS_R(uint8_t panel);

void JBD13_Init(void)
{
	U32 u32Tick = 0U;

    //JBD上电时序
    GPIO_SetPins(EN_1V8_PORT, EN_1V8_PIN);
    SysTimer_DelayMs(2);
    GPIO_SetPins(EN_AVDD_PORT, EN_AVDD_PIN);

    SysTimer_DelayMs(100);
    //GPIO_ResetPins(EN_AVEE_PORT, EN_AVEE_PIN);
    u32Tick = SysTimer_GetCurMs();
//    SysTimer_DelayMs(150U);
//    GPIO_SetPins(EN_AVEE_PORT, EN_AVEE_PIN);

#ifdef SIGNLE_TEST
    switch(su8Test)
    {
        case 0:
            SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
            break;
        case 1: 
            SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
            break;
        case 2:
            SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
            break;
        case 3:
            SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
            break;
        case 4: 
            SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
            break;
        case 5:
            SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
            break;
        default:
            
            break;
    }
    JBD13_SRAM_Init();
    JBD13_InitSingle();

#else

//	SysTimer_DelayMs(1);

//
//	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_00);
//	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_05);
//	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_06);
//	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);
//	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_00);
//	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_01);

    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
    JBD13_SRAM_Init();
    JBD13_InitSingle();

    SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
    JBD13_SRAM_Init();
	JBD13_InitSingle();
////
    SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
    JBD13_SRAM_Init();
    JBD13_InitSingle();
//
    SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
	JBD13_SRAM_Init();
	JBD13_InitSingle();


    SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
    JBD13_SRAM_Init();
    JBD13_InitSingle();
//
    SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
    JBD13_SRAM_Init();
    JBD13_InitSingle();

    //调镜像
    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
   	JBD13_WriteReg_16(0x20020e,0x0001);

   	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
   	JBD13_WriteReg_16(0x20020e,0x0001);



#endif

   	SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
	InitCfg(0);
	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
	InitCfg(1);
	SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
	InitCfg(2);

	SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
	InitCfg_CS_R(0);
	SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
	InitCfg_CS_R(1);
	SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
	InitCfg_CS_R(2);



//两侧FFLASH写进两侧Panle
//    InitJBDChannels(JBD_RIGHT,GPIO_PIN_07);
//
//    InitJBDChannels(JBD_LEFT,GPIO_PIN_00);

//白平衡等校准
    flash_iic();

//add test
//    JBD13_WriteReg_16(0x200b06,0x0000);                 // 1'b0：命令模式，1'b1：视频模式1'b0: cmd mode, 1'b1: video mode


    while(SysTimer_GetCurMs() - u32Tick < 200)
    {

    }

    GPIO_SetPins(EN_AVEE_PORT, EN_AVEE_PIN);




}

static void JBD13_SRAM_Init(void)
{

}

static void JBD13_SRAM_Init2(void)
{
	JBD13_WriteReg(0x03030300, 0x00000010); // Switch off PWM_CLK
	JBD13_WriteReg(0x03030144, 0x40000000); // Screen initialization
	JBD13_WriteReg(0x030001C8, 0x0029F1FF); // Set max resolution to cover all pixels including dummy ones
	JBD13_WriteReg(0x030001B8, 0x00000000); // Background gray level set to 0
	JBD13_WriteReg(0x030001C4, 0x00000001); // Mute enable
	JBD13_WriteReg(0x03000180, 0x2003D01B); // Background mode select
	JBD13_WriteReg(0x03030100, 0x80000011); // Display port enable
	JBD13_WriteReg(0x03040008, 0x00000001); // Trigger refresh, need to wait for 20ms
	SysTick_Delay(30U);

	JBD13_WriteReg(0x0100003C, 0x20021F3F); // XDP reset
	JBD13_WriteReg(0x0100003C, 0x2002003F); // XDP reset release
	JBD13_WriteReg(0x02006720, 0xFFFFFFFF); // MIPI interruption clear
	JBD13_WriteReg(0x02006724, 0xFFFFFFFF);
	JBD13_WriteReg(0x02006728, 0xFFFFFFFF);
	JBD13_WriteReg(0x02006740, 0xFFFFFFFF); // Error count reset
}

static void JBD13_InitSingle(void)
{
    U32 u32RegTmp = 0U;

    /*shijij add*/
    // mipi initialization
//    JBD13_WriteReg(0x200e04,0x0002);

    JBD13_WriteReg_16(0x200d30,0x00d7); 	// enable dsi启用 DSI（显示串行接口）
    JBD13_WriteReg_16(0x200d3a,0x070d); 	// enable dsi启用 DSI（显示串行接口）
    JBD13_WriteReg_16(0x200d3c,0x000b); 	// enable dsi启用 DSI（显示串行接口）
    JBD13_WriteReg_16(0x200d40,0x0007); 	// enable dsi启用 DSI（显示串行接口）
    JBD13_WriteReg_16(0x200d42,0x0008); 	// enable dsi启用 DSI（显示串行接口）



    JBD13_WriteReg(0x201004,0x00000001); 	// enable dsi启用 DSI（显示串行接口）

  	JBD13_WriteReg(0x20100c,0x00000007);    // 启用 EOTP（电子一次性可编程）功能enable eotp feature. skip this reg if the feature is not enabled in host.

  	JBD13_WriteReg(0x201028,0x00000001);    // 命令模式下有效的虚拟通道。低 4 位有效，每一位分别表示虚拟通道 0/1/2/3 的启用状态cmd mode valid virtual channel. The lower 4 bits are valid, with each bit indicating the enable status of virtual channel 0/1/2/3 respectively.
                              		// E.g., 0x3 represents VC0 and VC1 are both valid.
    JBD13_WriteReg(0x20102c,0x00000008);    // 内部时钟分频器internal clk dividers

    JBD13_WriteReg(0x202000,0x0000007d);    // 启用 D-PHY（物理层接口）enable dphy
    JBD13_WriteReg(0x2021e0,0x0000000e);    // THS-Settle（高速信号建立时间）THS-Settle, 150~300MHz: 0x6; 300~400 MHz: 0x8; 400~500 MHz: 0xb; 500~600 MHz: 0xe; 600~700 MHz: 0x10; 700~800 MHz: 0x12; 800~1000 MHz: 0x16;
                                    		// 1000~1200MHz: 0x1e; 1200~1400MHz: 0x23
    JBD13_WriteReg(0x202128,0x0000003f);    // enable continuous clock mode
    JBD13_WriteReg(0x2021f4,0x00000027);    // enable dphy trigger feature

    //add 9/23
    JBD13_WriteReg(0x201038,0x000002a0);    //（1）0x000004a0 （2）0x000002a0

    // panel initialization
    JBD13_WriteReg_16(0x200100,0x0032);                  // pixel current
    JBD13_WriteReg_16(0x200a00,0x000c);  //0a(120HZ)   0c(240HZ)            // sf bit 10 with refresh frequency 240Hz
    JBD13_WriteReg_16(0x200a02,0x0001);                 // enable panel display
    JBD13_WriteReg_16(0x200a04,0x0002);                 // enable panel data load
    JBD13_WriteReg_16(0x200a14,0x00c8);                 // luminance 亮度1388（500）1F4（50）3E8（100）FF（255）

    // algorithm initialization算法初始化
    JBD13_WriteReg_16(0x200200,0x0102);                 // gamma feature enabled with gamma lut 0 selected
    JBD13_WriteReg_16(0x200202,0x0100);                 // demura feature enabled with 1x1 demura data format (1bit+7bit) selected
    JBD13_WriteReg_16(0x200204,0x03ff);                 // pixel remapping value
    JBD13_WriteReg_16(0x200a1c,0x0000);                 // X-axis start coordinate
    JBD13_WriteReg_16(0x200a1e,0x017b);                 // X-axis end coordinate
    JBD13_WriteReg_16(0x200a20,0x0000);                 // Y-axis start coordinate
    JBD13_WriteReg_16(0x200a22,0x01f3);                 // Y-axis end coordinate
    JBD13_WriteReg_16(0x200a24,0x0a06);                 // bit[4:0] X-axis offset, bit[12:8] Y-axis offset
    JBD13_WriteReg_16(0x200b06,0x0000);                 // 1'b0：命令模式，1'b1：视频模式1'b0: cmd mode, 1'b1: video mode

    JBD13_WriteReg_16(0x200d34,0x80a1); 	// enable dsi启用 DSI（显示串行接口）
    JBD13_WriteReg_16(0x200204,0x03ff); 	// enable dsi启用 DSI（显示串行接口）


    JBD13_WriteReg_16(0x200a04,0x000f);                 //自刷新启用 + 帧同步信号 self refresh enable + frame sync signal


	// 4040 bist m
//	JBD13_WriteReg(0x200a14,0x100);  // luminance
//	JBD13_WriteReg(0x200100,0x001F);                    // pixel current
//	JBD13_WriteReg(0x200a00,0x000c);                    // sf bit 10 with refresh frequency 240Hz
//	JBD13_WriteReg(0x200b06,0x0000);                     // 1'b0: cmd mode, 1'b1: video mode
//
//	// choose one from the following two items to enable 100% display or 25% display
//
//	JBD13_WriteReg(0x200300,0x0BFF);                    // 100% display + 10bit pixel value 0x3FF for all pixels
//	JBD13_WriteReg(0x200300,0x5fff );                // 25% display + 10bit pixel value 0x3FF for only up left pixels within each 4-pixel group
//
//	JBD13_WriteReg(0x200a02,0x0001);                     // enable panel display
//	JBD13_WriteReg(0x200a04,0x0007);                    // self refresh enable + frame sync signal


//
}


//设置单个Panel亮度值
static void JBD13_SetBrightness(U16 Brightness)
{
    U32 regTmp = 0U;
    U32 regTmp1 = 0U;


    JBD13_WriteReg(0x0302AE00, 0x380);
    JBD13_WriteReg(0x0302AE04, 0x0104101E);
    regTmp = JBD13_ReadReg(0x0302AE00);
    regTmp = JBD13_ReadReg(0x0302AE38);
    regTmp1 = (regTmp & 0xFFFFE000) | (Brightness & 0x00001FFF); //设置亮度值

    JBD13_WriteReg(0x0302AE38, regTmp1);


}

//设置单个Panel电流值
static void JBD13_SetCurrent(U16 Current)
{

    U32 DataTemp = 0x10000 | Current;
    JBD13_WriteReg(0x0302ae90, DataTemp); //设置电流值

}

//设置亮度值百分比
static void JBD13_SetBrightnessPercent(U16 BrightnessPercent)
{
    U16 u16Brightness = 0U;
    if(BrightnessPercent > 100U)
    {
        BrightnessPercent = 100U;
    }
    u16Brightness = (BRIGHTNESS_MAX * BrightnessPercent) / 100U;

#ifdef SIGNLE_TEST
    switch(su8Test)
    {
        case 0:
            SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
            break;
        case 1:
            SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
            break;
        case 2:
            SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
            break;
        case 3:
            SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
            break;
        case 4:
            SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
            break;
        case 5:
            SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
            break;
        default:

            break;
    }
    JBD13_SetBrightness(u16Brightness);

#else
    //设置当前Addr
    SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
    JBD13_SetBrightness(u16Brightness);

    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
    JBD13_SetBrightness(u16Brightness);

    SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
    JBD13_SetBrightness(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
	JBD13_SetBrightness(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
	JBD13_SetBrightness(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
	JBD13_SetBrightness(u16Brightness);
#endif
}

uint16_t Ramvalue[6] = {0};
uint32_t TestRamAddr = 0x250000;
void Test_GetRam()
{
	static uint8_t flag = 0;


//	if (flag == 0)
//	{
//		flag = 1;
//		SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
//	}
//	Ramvalue[0] = JBD13_ReadReg(TestRamAddr);
	switch(flag)
	{
	case 0:
	    SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
	    Ramvalue[0] = JBD13_ReadReg(TestRamAddr);
		break;
	case 1:
	    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
	    Ramvalue[1] = JBD13_ReadReg(TestRamAddr);
		break;
	case 2:
	    SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
	    Ramvalue[2] = JBD13_ReadReg(TestRamAddr);
		break;
	case 3:
		SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
		Ramvalue[3] = JBD13_ReadReg(TestRamAddr);
		break;
	case 4:
		SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
		Ramvalue[4] = JBD13_ReadReg(TestRamAddr);
		break;
	case 5:
		SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
		Ramvalue[5] = JBD13_ReadReg(TestRamAddr);
		break;
	default:
		break;
	}
//
	flag++;
	if (flag >= 6)
	{
		flag = 0;
	}
}

//设置亮度值百分比
static void JBD13_SetCurrentPercent(U16 BrightnessPercent)
{
    U16 u16Brightness = 0U;
    if(BrightnessPercent > 100U)
    {
        BrightnessPercent = 100U;
    }
    u16Brightness = (200 * BrightnessPercent) / 100U;

#ifdef SIGNLE_TEST
    switch(su8Test)
    {
        case 0:
            SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
            break;
        case 1:
            SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
            break;
        case 2:
            SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
            break;
        case 3:
            SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
            break;
        case 4:
            SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
            break;
        case 5:
            SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
            break;
        default:

            break;
    }
    JBD13_SetCurrent(u16Brightness);

#else
    //设置当前Addr
    SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
    JBD13_SetCurrent(u16Brightness);

    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
    JBD13_SetCurrent(u16Brightness);

    SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
    JBD13_SetCurrent(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
	JBD13_SetCurrent(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
	JBD13_SetCurrent(u16Brightness);

	SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
	JBD13_SetCurrent(u16Brightness);
#endif
}

//Flash初始化
static void JBD13_FlashInit(void)
{
    //Flash初始化
    JBD13_WriteReg(0x1001800, 0x1100);  // Device initialization
    JBD13_WriteReg(0x1001804, 0x1100);
    JBD13_WriteReg(0x1001808, 0x1100);
    JBD13_WriteReg(0x100180c, 0x1100);
    JBD13_WriteReg(0x1001810, 0x1100);
    JBD13_WriteReg(0x1001814, 0x1100);
    JBD13_WriteReg(0x1000018, 0x10000);
    JBD13_WriteReg(0x1000018, 0x5);

    JBD13_WriteReg(0x2005000, 0x1);     // FMC initialization
    JBD13_WriteReg(0x2005030, 0x30);
    JBD13_WriteReg(0x2005024, 0x06);    // Flash write enable
    JBD13_WriteReg(0x200503c, 0x81);
}

//读取温度初始化
static void JBD13_ReadTemperatureSensorInit(void)
{
    JBD13_WriteReg(0x02003004, 0x0003635B); //Enable temperature read 
    JBD13_WriteReg(0x02003004, 0x0093635B); //Configure temperature calculation mode
}

//设置白平衡
static void JBD13_WhiteBalanceSettingLoadingSOP(void)
{
    U32 rdData = 0;
    U32 rdData2 = 0;
    U32 rdData3 = 0;

    JBD13_FlashInit(); // Flash初始化

    // DMA一线加载flash
    JBD13_WriteReg( 0x0200504C, 0x03000430);	// The SEAM address where to store the Lreg/Creg data
    JBD13_WriteReg( 0x0200502C, 0x31704);	// Flash Address where has burnt Lreg/Creg data
    JBD13_WriteReg( 0x02005040, 0x8);	// The length of data to be loaded, in bytes
    JBD13_WriteReg( 0x02005068, 0x030001);	// start to load

    U8 wait_cnt = 0;
    while (wait_cnt++ < 100) {
        rdData = JBD13_ReadReg(0x02005068); // bit0 value of the follow register turn to “0” 
        if ((rdData & 0x1) == 0)
            break;
            SysTimer_DelayUs(100);
    }

    rdData2 = JBD13_ReadReg(0x03000430); 
    rdData3 = JBD13_ReadReg(0x03000434);

    if(0xFFFFFFFF != rdData2)
    {
        U32 DataTemp = 0x10000 | rdData2;
        JBD13_WriteReg(0x0302ae90, DataTemp); //设置电流值
        JBD13_WriteReg(0x0302ae38, rdData3); //设置亮度值占空比
    }
}

//设置偏移、镜像、翻转
static void JBD13_WhiteOffsetMirrorFlipLoadingSOP(void)
{
    U32 rdData = 0;
    U32 rdData2 = 0;
    U32 rdData3 = 0;

    JBD13_FlashInit(); // Flash初始化

    // DMA一线加载flash
    JBD13_WriteReg( 0x0200504C, 0x03000430);	// The SEAM address where to store the Lreg/Creg data
    JBD13_WriteReg( 0x0200502C, 0x31404);	// Flash Address where has burnt Lreg/Creg data
    JBD13_WriteReg( 0x02005040, 0x12);	// The length of data to be loaded, in bytes
    JBD13_WriteReg( 0x02005068, 0x030001);	// start to load

    U8 wait_cnt = 0;
    while (wait_cnt++ < 100) {
        rdData = JBD13_ReadReg(0x02005068); // bit0 value of the follow register turn to “0” 
        if ((rdData & 0x1) == 0)
            break;
            SysTimer_DelayUs(100);
    }

    rdData = JBD13_ReadReg(0x03000430); 
    rdData2 = JBD13_ReadReg(0x03000434);
    rdData3 = JBD13_ReadReg(0x03000438);

    //if(su8CurAddr == JBD13_G_ADDR)
    {
		if(0xFFFFFFFF != rdData)
		{
			JBD13_WriteReg(0x03030004, rdData);
			JBD13_WriteReg(0x03030008, rdData2);

			JBD13_WriteReg(0x0300015C, rdData3);
			//JBD13_ModifyRegBit(0x0300015C, JBD13_REG_MASK_29, JBD13_REG_MASK_29); //设置偏移值
		}
    }
}

//读取温度
S16 JBD13_ReadTemperatureSensor(U8 LR, U8 addr)
{
//    U32 rdData = 0;
//    U32 rdData2 = 0;
//
//    S16 s16Ret = 0;
//
//    SetCurJBD(LR, addr); //设置当前Addr
//
//
//    //jiao add
//    rdData2 = JBD13_ReadReg(0x200906); //读取温度值 0x200402(原0x0200300C)0x200a14
//
//    if(rdData2==0)
//    {
//        JBD13_WriteReg_16(0x200402,0x1);
//        rdData = JBD13_ReadReg(0x200404); //读取温度值 0x200404(原0x0200300C)
//        JBD13_WriteReg_16(0x200404,0x0);
//    }
//    else{
//        rdData = JBD13_ReadReg(0x200404); //读取温度值 0x200402(原0x0200300C)
//
//    }
//
//    // 定义Temp = f(Code)公式的系数
//	   double a4 = -1.08168E-13;
//	   double a3 = 1.73665E-09;
//	   double a2 = -1.48650E-05;
//	   double a1 = 9.32829E-02;
//	   double a0 = -5.45788E+01;
//
//   // 计算Code的4次方、3次方、2次方
//	   double code = rdData & 0xFFF;
//	   double code_pow4 = pow(code, 4);
//	   double code_pow3 = pow(code, 3);
//	   double code_pow2 = pow(code, 2);
//
////    float fTemp = (rdData & 0x3FF) * 1.0f;//提取低10位有效数据
////	   double fTemp = (rdData & 0xFFF) * 1.0f;//提取低12位有效数据
//
//// 根据Temp = f(Code) = a4*code^4 + a3*code^3 + a2*code^2 + a1*code + a0 计算温度
//	   double fTemp = a4 * code_pow4 + a3 * code_pow3 + a2 * code_pow2 + a1 * code + a0;
//
////    fTemp = (fTemp - 118) / 815 * 165 - 40; //转换为实际温度值
//    s16Ret = (S16)fTemp; //转换为实际温度值
//
//    return s16Ret;


	U32 rdData = 0;
	    S16 s16Ret = 0;

	    SetCurJBD(LR, addr); //设置当前Addr

	    rdData = (U32)JBD13_ReadReg(0x0200300C); //读取温度值 0x200404

	    // 定义Temp = f(Code)公式的系数
		   double a4 = -1.08168E-13;
		   double a3 = 1.73665E-09;
		   double a2 = -1.48650E-05;
		   double a1 = 9.32829E-02;
		   double a0 = -5.45788E+01;

	   // 计算Code的4次方、3次方、2次方
		   double code = rdData;
		   double code_pow4 = pow(code, 4);
		   double code_pow3 = pow(code, 3);
		   double code_pow2 = pow(code, 2);

	//    float fTemp = (rdData & 0x3FF) * 1.0f;//提取低10位有效数据
		   double fTemp = (rdData & 0xFFF) * 1.0f;//提取低12位有效数据

	// 根据Temp = f(Code) = a4*code^4 + a3*code^3 + a2*code^2 + a1*code + a0 计算温度
		 fTemp = a4 * code_pow4 + a3 * code_pow3 + a2 * code_pow2 + a1 * code + a0;

	//    fTemp = (fTemp - 118) / 815 * 165 - 40; //转换为实际温度值
	    s16Ret = (S16)fTemp; //转换为实际温度值

	    return s16Ret;
}

void JBD13_Task(void)
{
    static U32 regTmpL = 0U;
    static U32 regTmpR = 0U;
    static U32 regTmpCrc = 0U;
    static U32 regTmpECC = 0U;

    static U16 su16BrightnessOld = 100;

//    SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//    regTmpCrc = JBD13_ReadReg(0x02006750);
//    regTmpECC = JBD13_ReadReg(0x0200675C);

    	/*扫描IIC设备*/
    	SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
    	JBD13_WriteReg_16(0x20020e,0x0001);

    	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
    	JBD13_WriteReg_16(0x20020e,0x0001);


//        SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
//        JBD13_WriteReg(0x200204,0x03ff);
//
//        SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
//        JBD13_WriteReg(0x200204,0x03ff);

//		SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//        JBD13_WriteReg(0x200204,0x03ff);



//        SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
//        JBD13_WriteReg(0x200204,0x03ff);
//
//        SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
//        JBD13_WriteReg(0x200204,0x03ff);



//    su16BrightnessPercent = GetBlkPercent();
//    if(su16BrightnessOld != su16BrightnessPercent)
//    {
//        su16BrightnessOld = su16BrightnessPercent;
//        JBD13_SetBrightnessPercent(su16BrightnessPercent);
//        //JBD13_SetCurrentPercent(su16BrightnessPercent);
//    }

#ifdef SIGNLE_TEST
    switch(su8Test)
    {
        case 0:
            SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
            break;
        case 1: 
            SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
            break;
        case 2:
            SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
            break;
        case 3:
            SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
            break;
        case 4: 
            SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
            break;
        case 5:
            SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
            break;
        default:
            
            break;
    }

    regTmpL = JBD13_ReadReg(0x03030144);
#else
//    //测试读寄存器
//    SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
//    regTmpL = JBD13_ReadReg(0x200a14);
//
//    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
//    regTmpL = JBD13_ReadReg(0x200a14);
//
//    SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
//    regTmpL = JBD13_ReadReg(0x200a14);
//
//    SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
//    regTmpR = JBD13_ReadReg(0x200a14);
//
//    SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//    regTmpR = JBD13_ReadReg(0x200a14);
//
//    SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
//    regTmpR = JBD13_ReadReg(0x200a14);

#endif
}

U32 JBD_ReadReg(U8 LR, U8 addr, U32 RegAddr)
{
	SetCurJBD(LR, addr);
	return JBD13_ReadReg(RegAddr);
}


static void JBD13_InitSingle2(void)
{
	U32 u32RegTmp = 0;

	// SRAM init
	JBD13_WriteReg(0x03030300, 0x00000010);   // Switch off PWM CLK
	JBD13_WriteReg(0x03030144, 0x40000000);   //Panel initialization
	JBD13_WriteReg(0x030001C8, 0x0029F1FF);  //MUTE set max resolution
	JBD13_WriteReg(0x030001B8, 0x00000000);  //Background gray value set to 0
	JBD13_WriteReg(0x030001C4, 0x00000001);  //MUTE enable
	JBD13_WriteReg(0x03000180, 0x2003d01B);  //Display background color mode
	JBD13_WriteReg(0x03030100, 0x80000011);  //Display port enable
	JBD13_WriteReg(0x03040008, 0x00000001);

	SysTick_Delay(30U);	// wait for 30ms

	JBD13_WriteReg(0x0100003C, 0x20021F3F);	//XDP reset
	JBD13_WriteReg(0x0100003C, 0x2002003F);	//XDP reset release

	// Clear MIPI interrupt
	JBD13_WriteReg(0x02006720, 0xFFFFFFFF);
	JBD13_WriteReg(0x02006724, 0xFFFFFFFF);
	JBD13_WriteReg(0x02006728, 0xFFFFFFFF);
	JBD13_WriteReg(0x02006740, 0xFFFFFFFF);	//Error count clear

	//MIPI PCS
	JBD13_WriteReg(0x02007228, 0x000C33FF);
	JBD13_WriteReg(0x02007010, 0x00000004);
	JBD13_WriteReg(0x02007DFC, 0xFFFFFFFF);
	JBD13_WriteReg(0x020072C0, 0x00000001);
	JBD13_WriteReg(0x020072C0, 0x00000000);
	//MIPI CTRL
	JBD13_WriteReg(0x0200600C, 0x00000001);
	JBD13_WriteReg(0x020060A8, 0x00002263);
	JBD13_WriteReg(0x02006014, 0x00000200);
	JBD13_WriteReg(0x02006200, 0x00000001);
	JBD13_WriteReg(0x02006230, 0x00000000);	//0x00000000:video_mode, 0x00000001:command_mode
	JBD13_WriteReg(0x02006700, 0x001FFFFF);
	JBD13_WriteReg(0x02006704, 0x003FFFFF);
	JBD13_WriteReg(0x02006708, 0x00181BFF);
	JBD13_WriteReg(0x02006160, 0x0001FFFF);
	JBD13_WriteReg(0x02006788, 0x0200001F);
	JBD13_WriteReg(0x02006000, 0x00020002);
	JBD13_WriteReg(0x01000090, 0x00600F86);
	JBD13_WriteReg(0x02006000, 0x00000002);

    if(su8CurAddr == JBD13_R_ADDR)
    {
    	//XDP: resolution, refresh , pixel current, algorithm setting
    	JBD13_WriteReg(0x03040000, 0x00000103); //9 bit:MIPI signal select 0-video mode;1-commond mode;
    }
    else if(su8CurAddr == JBD13_G_ADDR)
    {
		//XDP: resolution, refresh , pixel current, algorithm setting
		JBD13_WriteReg(0x03040000, 0x00004103); // G
    }
    else
    {
		//XDP: resolution, refresh , pixel current, algorithm setting
		JBD13_WriteReg(0x03040000, 0x00008103); // B
    }

	JBD13_WriteReg(0x030000D0, 0x01DF027f);  //480*640
	JBD13_WriteReg(0x03000080, 0x00000100);
	JBD13_WriteReg(0x03030300, 0x00000000);
	JBD13_WriteReg(0x03041004, 0x00000001);
	JBD13_WriteReg(0x0100003C, 0x2243003F);  //54M(60Hz)
	JBD13_WriteReg(0x02000030, 0x0000FF03);  //Current Mirror set 1X
	JBD13_WriteReg(0x0302AE90, 0x0001005A);  //Pixel Current 1.6uA

	// CRG：DLL output colock
	JBD13_WriteReg(0x010000AC, 0x00080005);
	JBD13_WriteReg(0x010000AC, 0x00080001);
	JBD13_WriteReg(0x010000E4, 0x00080005);
	JBD13_WriteReg(0x010000E4, 0x00080001);
	JBD13_WriteReg(0x010000EC, 0x00080005);
	JBD13_WriteReg(0x010000EC, 0x00080001);
	JBD13_WriteReg(0x010000AC, 0x00080003);
	JBD13_WriteReg(0x010000E4, 0x00080003);
	JBD13_WriteReg(0x010000EC, 0x00080003);
	JBD13_WriteReg(0x01000002, 0x00000000);
	JBD13_WriteReg(0x0100002c, 0x00000000);
	// CORE CTRL：VDD、MVDD、OSCVDD selection
	JBD13_WriteReg(0x02000040, 0x0020C209);
	JBD13_WriteReg(0x02000044, 0x0000448A);
	JBD13_WriteReg(0x02000048, 0x00002088);
	// Auto initialization check enable
	JBD13_WriteReg(0x02000084, 0x00000002);
	// CMD TOP：DCS&MCS unlock
	JBD13_WriteReg(0x02001020, 0x5a5a5a5a);
	// LTC on   Brightnesss compensation with temperature variations
	JBD13_WriteReg(0x0302AE68, 0x00000001);
	// PMC, Over temperature monitor
	JBD13_WriteReg(0x02003004, 0x0003635B);  //Set the default value
	JBD13_WriteReg(0x02003004, 0x05B1DBA5); // Set the min and max temperature value
	// Error interruption configuration
	JBD13_WriteReg(0x02000004, 0x00000202);
	JBD13_WriteReg(0x0200501C, 0x00006020);   //FMC transfer overtime interruption
	JBD13_WriteReg(0x03000090, 0xC0000000);   // BCMG, Demura parameters check error interruption

    if(su8CurAddr == JBD13_R_ADDR)
    {
		JBD13_WriteReg(0x03040000, 0x00011103);  // Red. Bit 12 and 16 are used for interruption configurations. They can only be configured once.
    }
    else if(su8CurAddr == JBD13_G_ADDR)
    {
		JBD13_WriteReg(0x03040000, 0x00015103);  //Green set
    }
    else
    {
		JBD13_WriteReg(0x03040000, 0x00019103);  //Blue set
    }

	JBD13_WriteReg(0x02000004, 0x00000200); //ESD interrupt config
	JBD13_WriteReg(0x01001038, 0x00000001); //Error flag IO multiplexing setting

	// OSC trim
	JBD13_WriteReg(0x010031A0, 0x00010000);
	JBD13_WriteReg(0x010031c8, 0x00000164);
	JBD13_WriteReg(0x010031A0, 0x00010000);
	JBD13_WriteReg(0x010031A0, 0x00030000);

	// FMC reset
	JBD13_WriteReg(0x01001800, 0x00001100);   // Enhance the panel drive capability to flash IO
	JBD13_WriteReg(0x01001804, 0x00001100);
	JBD13_WriteReg(0x01001808, 0x00001100);
	JBD13_WriteReg(0x0100180c, 0x00001100);
	JBD13_WriteReg(0x01001810, 0x00001100);
	JBD13_WriteReg(0x01001814, 0x00001100);
	JBD13_WriteReg(0x01000018, 0x00010000);
	JBD13_WriteReg(0x01000018, 0x00000005);
	JBD13_WriteReg(0x02005000, 0x00000001);
	JBD13_WriteReg(0x02005030, 0x00000030);
	// Flash write enable
	JBD13_WriteReg(0x02005024, 0x00000006);
	JBD13_WriteReg(0x0200503c, 0x00000081);
	// Gamma load
	JBD13_WriteReg(0x0200504c, 0x0302AF00);
	JBD13_WriteReg(0x0200502c, 0x00001000);
	JBD13_WriteReg(0x02005040, 0x00001154);
	JBD13_WriteReg(0x02005068, 0x00030001);

	// If 0x2005068 bit0==0; load Gamma status check: read bit0 of this Reg until turn to “0”
    u32RegTmp = JBD13_ReadReg(0x02005068);
    while((u32RegTmp & 0x00000001) == 0x00000001)
    {
        u32RegTmp = JBD13_ReadReg(0x02005068);
    }

	//Gamma on
	JBD13_WriteReg(0x0302AE00, 0x00000380);
	JBD13_WriteReg(0x0302AE04, 0x0104101D);  //Dimming off

	//Demura load
	JBD13_WriteReg(0x0200504c, 0x03000400);
	JBD13_WriteReg(0x0200502c, 0x00003000);
	JBD13_WriteReg(0x02005040, 0x00028CB0);
	JBD13_WriteReg(0x02005068, 0x00030001);

	// If 0x2005068 bit0==0; load Gamma status check: read bit0 of this Reg until turn to “0”
    u32RegTmp = JBD13_ReadReg(0x02005068);
    while((u32RegTmp & 0x00000001) == 0x00000001)
    {
        u32RegTmp = JBD13_ReadReg(0x02005068);
    }

	// Demura
	JBD13_WriteReg(0x030001D0, 0x00201837); //data remapping
	JBD13_WriteReg(0x030001D4, 0x00000730); //data remapping gain
	JBD13_WriteReg(0x03000200, 0x00000019); //Demura on
	JBD13_WriteReg(0x03000204, 0x00000003); //Demura gain

	// Dither off
    JBD13_WriteReg(0x0302C600, 0x001CC850);

	// Random scan off
	JBD13_WriteReg(0x0303031C, 0x00000000);
	JBD13_WriteReg(0x03030320, 0x00000000);
	JBD13_WriteReg(0x03030324, 0x00000000);
	JBD13_WriteReg(0x03030328, 0x00000000);
	JBD13_WriteReg(0x0303032C, 0x00000000);

	// state = CFG_END
	JBD13_WriteReg(0x02000070, 0x00000002);

    JBD13_WhiteBalanceSettingLoadingSOP(); //设置白平衡


    //U32 rdData = JBD13_ReadReg(0x03030004);
	JBD13_WhiteOffsetMirrorFlipLoadingSOP(); //设置偏移、镜像、翻转
    // if(su8CurAddr == JBD13_G_ADDR)
    // {
    // 	U32 HOffset = 4;
    // 	JBD13_WriteReg(0x03030004, rdData | 0x01);
	// 	JBD13_WriteReg(0x03030008, HOffset << 4 | 0x1);
	// 	JBD13_WriteReg(0x0300015C, (HOffset << 12) | JBD13_REG_MASK_29);
    // }

    JBD13_ReadTemperatureSensorInit(); //温度传感器初始化

    JBD13_WriteReg(0x03030100,0x80000011);
}


static void ReadSpiDataToU16(uint32_t spi_addr, uint8_t is_cs_right, uint16_t data_arr[6]) {
    uint8_t buf[12];  // 单次固定读取12字节

    // 根据CS选择对应的SPI读取函数
    if (is_cs_right == 0) {
        Read12BytesFromSPI(spi_addr, buf);
    } else {
        Read12BytesFromSPI_CS_R(spi_addr, buf);
    }

    // 字节序转换（小端：buf[低字节] << 8 | buf[高字节]），统一逻辑避免重复
    data_arr[0] = (uint16_t)(buf[1] | (buf[0] << 8));  // 对应原data1
    data_arr[1] = (uint16_t)(buf[3] | (buf[2] << 8));  // 对应原data2
    data_arr[2] = (uint16_t)(buf[4] | (buf[4] << 8));  // 对应原data3（注意：此处原逻辑可能有误，暂保留）
    data_arr[3] = (uint16_t)(buf[5] | (buf[6] << 8));  // 对应原data4
    data_arr[4] = (uint16_t)(buf[9] | (buf[8] << 8));  // 对应原data5
    data_arr[5] = (uint16_t)(buf[11] | (buf[10] << 8));// 对应原data6
}


static void WriteJbdConfig(uint8_t jbd_side, uint32_t jbd_color, const uint16_t data_arr[6]) {
    SetCurJBD(jbd_side, jbd_color);  // 切换到目标JBD设备
    JBD13_WriteReg_16(0x200a24, data_arr[0]);  // offset（原data1）
    JBD13_WriteReg_16(0x200c22, data_arr[1]);  // rotation（原data2）
    JBD13_WriteReg_16(0x20020e, data_arr[2]);  // flip（原data3）
    JBD13_WriteReg_16(0x200A14, data_arr[4]);  // l_reg（原data5）
    JBD13_WriteReg_16(0x200100, data_arr[5]);  // c_reg（原data6）
}


void flash_iic() {

    const uint32_t spi_addr[3] = {
        0x78000,    // R通道SPI地址
        0x0F8000,   // G通道SPI地址
        0x178000    // B通道SPI地址
    };

    const uint32_t jbd_color[3] = {
        JBD13_R_ADDR,
        JBD13_G_ADDR,
        JBD13_B_ADDR
    };

    uint16_t data_buf[6];  // 复用缓冲区，存储单次读取的6个u16数据


    for (uint8_t color_idx = 0; color_idx < 3; color_idx++) {
        //处理CS_L（左侧SPI）
        ReadSpiDataToU16(spi_addr[color_idx], 0, data_buf);  // 0=CS_L
        WriteJbdConfig(JBD_RIGHT, jbd_color[color_idx], data_buf);  // 右侧JBD

        //处理CS_R（右侧SPI）
        ReadSpiDataToU16(spi_addr[color_idx], 1, data_buf);  // 1=CS_R
        WriteJbdConfig(JBD_LEFT, jbd_color[color_idx], data_buf);   // 左侧JBD
    }

    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
	JBD13_WriteReg_16(0x20020e,0x0001);

	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
	JBD13_WriteReg_16(0x20020e,0x0001);

}


//void flash_iic()
//{
//	uint32_t spiStartAddr = 0x78000;
//	uint32_t spiStartAddr1 = 0x0F8000;
//
//	uint32_t spiStartAddr2 = 0x178000;
//
//	uint8_t buf[12];
//	uint16_t data1 = 0;
//	uint16_t data2 = 0;
//	uint16_t data3 = 0;
//
//	uint16_t data4 = 0;
//	uint16_t data5 = 0;
//	uint16_t data6 = 0;
////两侧R
//	//CS_L
//	Read12BytesFromSPI(spiStartAddr,buf);
//#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//
//    SetCurJBD(JBD_RIGHT, JBD13_R_ADDR);
//    JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//    JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//	//CS_R
//	Read12BytesFromSPI_CS_R(spiStartAddr,buf);
//	#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//
//	SetCurJBD(JBD_LEFT, JBD13_R_ADDR);
//	 JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//	JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//
////两侧G
//	//CS_L
//	Read12BytesFromSPI(spiStartAddr1,buf);
//#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//
//	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//	 JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//	JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//	//CS_R
//	Read12BytesFromSPI_CS_R(spiStartAddr1,buf);
//	#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//	SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
//	 JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//	JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//
////两侧B
//	//CS_L
//	Read12BytesFromSPI(spiStartAddr2,buf);
//#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//
//	SetCurJBD(JBD_RIGHT, JBD13_B_ADDR);
//	 JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//	JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//	//CS_R
//	Read12BytesFromSPI_CS_R(spiStartAddr2,buf);
//#if 0
//	data1 =  (uint16_t)(buf[0] |  (buf[1] << 8));
//	data2 =  (uint16_t)(buf[2] |  (buf[3] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[5] << 8));
//	data4 =  (uint16_t)(buf[6] |  (buf[7] << 8));
//	data5 =  (uint16_t)(buf[8] |  (buf[9] << 8));
//	data6 =  (uint16_t)(buf[10] |  (buf[11] << 8));
//#else
//	data1 =  (uint16_t)(buf[1] |  (buf[0] << 8));
//	data2 =  (uint16_t)(buf[3] |  (buf[2] << 8));
//	data3 =  (uint16_t)(buf[4] |  (buf[4] << 8));
//	data4 =  (uint16_t)(buf[5] |  (buf[6] << 8));
//	data5 =  (uint16_t)(buf[9] |  (buf[8] << 8));
//	data6 =  (uint16_t)(buf[11] |  (buf[10] << 8));
//#endif
//	SetCurJBD(JBD_LEFT, JBD13_B_ADDR);
//	 JBD13_WriteReg_16(0x200a24,data1);//offset
//	JBD13_WriteReg_16(0x200c22,data2);//rotation
//	JBD13_WriteReg_16(0x20020e,data3);//flip
//	JBD13_WriteReg_16(0x200A14,data5);//l_reg
//	JBD13_WriteReg_16(0x200100,data6);//c_reg
//
//
//    //调镜像
//    SetCurJBD(JBD_LEFT, JBD13_G_ADDR);
//	JBD13_WriteReg_16(0x20020e,0x0001);
//
//	SetCurJBD(JBD_RIGHT, JBD13_G_ADDR);
//	JBD13_WriteReg_16(0x20020e,0x0001);
//}

//GetDemura len:0x1000 start
//Gamma len:0x32000



int32_t Read12BytesFromSPI(uint32_t spiStartAddr, uint8_t* pDataBuf)
{
    // 检查参数有效性
    if (pDataBuf == NULL) {
        return -1;  // 缓冲区为空
    }

    uint8_t spiTxBuf[4];       // SPI命令和地址缓冲区
    const uint32_t DATA_LENGTH = 12;  // 固定读取12字节数据

    // 准备SPI读取命令和起始地址
    spiTxBuf[0] = SPI_READ_CMD;                     // 读取命令
    spiTxBuf[1] = (uint8_t)((spiStartAddr >> 16) & 0xFF);  // 地址高8位
    spiTxBuf[2] = (uint8_t)((spiStartAddr >> 8) & 0xFF);   // 地址中8位
    spiTxBuf[3] = (uint8_t)(spiStartAddr & 0xFF);          // 地址低8位

    // 执行SPI读取
    GPIO_ResetPins(GPIO_PORT_A, GPIO_PIN_07);  // 使能从设备
    int32_t ret = SPI_Trans(SPI_UNIT, spiTxBuf, 4, 0xFF);  // 发送命令和地址

    if (ret == 0) {
        // 发送成功，接收12字节数据
        ret = SPI_Receive(SPI_UNIT, pDataBuf, DATA_LENGTH, 0xFF);
    }

    GPIO_SetPins(GPIO_PORT_A, GPIO_PIN_07);    // 禁用从设备，无论成功失败都需要执行

    return ret;  // 返回SPI操作结果
}

int32_t Read12BytesFromSPI_CS_R(uint32_t spiStartAddr, uint8_t* pDataBuf)
{
    // 检查参数有效性
    if (pDataBuf == NULL) {
        return -1;  // 缓冲区为空
    }

    uint8_t spiTxBuf[4];       // SPI命令和地址缓冲区
    const uint32_t DATA_LENGTH = 12;  // 固定读取12字节数据

    // 准备SPI读取命令和起始地址
    spiTxBuf[0] = SPI_READ_CMD;                     // 读取命令
    spiTxBuf[1] = (uint8_t)((spiStartAddr >> 16) & 0xFF);  // 地址高8位
    spiTxBuf[2] = (uint8_t)((spiStartAddr >> 8) & 0xFF);   // 地址中8位
    spiTxBuf[3] = (uint8_t)(spiStartAddr & 0xFF);          // 地址低8位

    // 执行SPI读取
    GPIO_ResetPins(GPIO_PORT_A, GPIO_PIN_00);  // 使能从设备
    int32_t ret = SPI_Trans(SPI_UNIT, spiTxBuf, 4, 0xFF);  // 发送命令和地址

    if (ret == 0) {
        // 发送成功，接收12字节数据
        ret = SPI_Receive(SPI_UNIT, pDataBuf, DATA_LENGTH, 0xFF);
    }

    GPIO_SetPins(GPIO_PORT_A, GPIO_PIN_00);    // 禁用从设备，无论成功失败都需要执行

    return ret;  // 返回SPI操作结果
}



