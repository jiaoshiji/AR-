/*
 * vcp_uart.c
 *
 *  Created on: 2024年3月18日
 *      Author: chaoz13
 */

#include "../../../../source/usb/vcp_uart.h"

#include "hc32_ll_def.h"
#include <string.h>
#include "../../../../source/crc32.h"
#include "../../../../source/eeprom.h"
#include "../../../../source/sys_timer.h"
#include "../../../../source/usb/cdc_data_process.h"
#include "hc32f4xx_conf.h"
#include "eeprom.h"
#include "IIC_adapt.h"
#include "JBD13VGA.h"
#include "main.h"

#define Data_Pos    (12U)
#define MsgID_Pos    (8U)

volatile static U32 su32RxBufIndex_In = 0U;
volatile static U32 su32RxBufIndex_Out = 0U;
volatile static U32 su32LT7911_Vsync_tick = 0U;
volatile static U32 su32KeyValue = 0U;

volatile static bool sbSendVsyncFlag = FALSE;
volatile static bool sbSendKeyValueFlag = FALSE;

static U16 su16TxSn = 0xFFFF;

tUnUartIMU sIMUData;
tUnUartPeriod sPeriodData;
tUnUartRes sResData;
tUnUartVSync sVsyncData;
tUnstKeyValue sKeyValueData;
tUnUartCal sCalData;
tUnTempValue sTempValue;

static void addUartCrc(tStUartHeader *header)
{
    U32 len = MK_LE16(header->len);
    *(U32 *)((U8 *)&header->msgID + len) = MK_BE32(crc32_Calculate(&header->msgID, len));
}

static int uartI2cWriteReg(int device, U32 RegAddr, U8 data)
{
    U8 tx_buf[4];
    tIIC_Chnl ch;
    U8 slv;
    U16 wlen = 2;

    switch (device)
    {
    case GLASS_DEVICE_IMU:
        tx_buf[0] = (U8) RegAddr;
        tx_buf[1] = data;

        ch = eIIC_IMU;
        slv = ICM42688_ADDR;
        wlen = 2;
        break;

    case GLASS_DEVICE_RDC:
        tx_buf[0] = RegAddr >> 8;
        tx_buf[1] = RegAddr;
        tx_buf[2] = data;

        ch = eIIC_RDC;
        slv = RDC200A_ADDR;
        wlen = 3;
        break;

    case GLASS_DEVICE_OPT3001:
        tx_buf[0] = RegAddr;
        tx_buf[1] = data >> 8;
        tx_buf[2] = data;

        ch = eIIC_OPT_VCNL;
        slv = OPT3001_ADDR;
        wlen = 3;
        break;

    case GLASS_DEVICE_VCNL4030:
        tx_buf[0] = RegAddr;
        tx_buf[1] = data;
        tx_buf[2] = data >> 8;

        ch = eIIC_OPT_VCNL;
        slv = VCNL4030_ADDR;
        wlen = 3;
        break;

    case GLASS_DEVICE_ISL97900_1:

        tx_buf[0] = RegAddr;
        tx_buf[1] = data;

        ch = eIIC_RDC;
        slv = ISL97900_1_ADDR;
        wlen = 2;
        break;

    case GLASS_DEVICE_ISL97900_2:

        tx_buf[0] = RegAddr;
        tx_buf[1] = data;

        ch = eIIC_RDC;
        slv = ISL97900_2_ADDR;
        wlen = 2;
        break;

    case JBD_L_R:
        ch = eIIC_RDC;
        slv = JBD13_R_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;

    case JBD_L_G:
        ch = eIIC_RDC;
        slv = JBD13_G_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_L_B:
        ch = eIIC_RDC;
        slv = JBD13_B_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_R_R:
        ch = eIIC_IMU;
        slv = JBD13_R_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_R_G:
        ch = eIIC_IMU;
        slv = JBD13_G_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_R_B:
        ch = eIIC_IMU;
        slv = JBD13_B_ADDR;
        wlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;

    default:
        return -1; // unknown
    }

    IIC_Master_Send(ch, slv, tx_buf, wlen); // 发送寄存器地址与数据
    return 0;
}

static int uartI2cReadReg(int device, U32 RegAddr, U32 *out_)
{
    U8 tx_buf[4], rx_buf[4] = {0};
    tIIC_Chnl ch;
    U8 slv;
    U16 wlen = 1, rlen = 1;
    U8 tmp;

    switch (device)
    {
    case GLASS_DEVICE_IMU:
        ch = eIIC_IMU;
        slv = ICM42688_ADDR;
        wlen = 1;
        rlen = 1;

        rx_buf[0] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr;
        break;

    case GLASS_DEVICE_RDC:
        ch = eIIC_RDC;
        slv = RDC200A_ADDR;
        wlen = 2;
        rlen = 1;

        rx_buf[0] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr >> 8;
        tx_buf[1] = RegAddr;
        break;

    case GLASS_DEVICE_OPT3001:
        ch = eIIC_OPT_VCNL;
        slv = OPT3001_ADDR;
        wlen = 1;
        rlen = 2;

        rx_buf[0] = 0; //每次都初始化为0
        rx_buf[1] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr;
        break;

    case GLASS_DEVICE_VCNL4030:

        ch = eIIC_OPT_VCNL;
        slv = VCNL4030_ADDR;
        wlen = 1;
        rlen = 2;

        rx_buf[0] = 0; //每次都初始化为0
        rx_buf[1] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr;
        break;

    case GLASS_DEVICE_ISL97900_1:
        ch = eIIC_RDC;
        slv = ISL97900_1_ADDR;
        wlen = 1;
        rlen = 1;

        rx_buf[0] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr;
        break;

    case GLASS_DEVICE_ISL97900_2:
        ch = eIIC_RDC;
        slv = ISL97900_2_ADDR;
        wlen = 1;
        rlen = 1;

        rx_buf[0] = 0; //每次都初始化为0
        tx_buf[0] = RegAddr;
        break;

    case JBD_L_R:
        ch = eIIC_RDC;
        slv = JBD13_R_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
    	break;

    case JBD_L_G:
        ch = eIIC_RDC;
        slv = JBD13_G_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;

    case JBD_L_B:
        ch = eIIC_RDC;
        slv = JBD13_B_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_R_R:
        ch = eIIC_IMU;
        slv = JBD13_R_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;

    case JBD_R_G:
        ch = eIIC_IMU;
        slv = JBD13_G_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;
    case JBD_R_B:
        ch = eIIC_IMU;
        slv = JBD13_B_ADDR;
        wlen = 4;
        rlen = 4;
        tx_buf[0] = RegAddr >> 24;
        tx_buf[1] = RegAddr >> 16;
        tx_buf[2] = RegAddr >> 8;
        tx_buf[3] = RegAddr;
        break;

    default:
        return -1; // unknown
    }

    IIC_Master_Send(ch, slv, tx_buf, wlen); // 发送寄存器地址与数据

    IIC_Master_Receive(ch, slv, rx_buf, rlen); // 读取寄存器数据

    if(device == GLASS_DEVICE_OPT3001)
    {
        tmp = rx_buf[1];
        rx_buf[1] = rx_buf[0];
        rx_buf[0] = tmp; //高低字节翻转
    }
    memcpy(out_, rx_buf, 4);
    return 0;
}

void vpc_uart_init(void)
{
    //周期发送IMU数据
    sIMUData.stIMU.sync = 0xAA550FF0;
    sIMUData.stIMU.lenH = 0;
    sIMUData.stIMU.lenL = IMU_DATA_NUM + 4U;
    sIMUData.stIMU.lenHReverse = ~sIMUData.stIMU.lenH;
    sIMUData.stIMU.lenLReverse = ~sIMUData.stIMU.lenL;
    sIMUData.stIMU.msgIDH = 0x0;
    sIMUData.stIMU.msgIDL = 0x0;
    sIMUData.stIMU.snH = 0U;
    sIMUData.stIMU.snL = 0U;

    sPeriodData.stPeriod.sync = 0xAA550FF0;
    sPeriodData.stPeriod.lenH = 0;
    sPeriodData.stPeriod.lenL = PERIOD_DATA_NUM + 4U;
    sPeriodData.stPeriod.lenHReverse = ~sPeriodData.stPeriod.lenH;
    sPeriodData.stPeriod.lenLReverse = ~sPeriodData.stPeriod.lenL;
    sPeriodData.stPeriod.msgIDH = 0x0;
    sPeriodData.stPeriod.msgIDL = 0x01;
    sPeriodData.stPeriod.snH = 0U;
    sPeriodData.stPeriod.snL = 0U;

    //应答请求标定数据
    sResData.stRes.sync = 0xAA550FF0;
    sResData.stRes.lenH = 0;
    sResData.stRes.lenL = RES_DATA_NUM + 4U;
    sResData.stRes.lenHReverse = ~sResData.stRes.lenH;
    sResData.stRes.lenLReverse = ~sResData.stRes.lenL;
    sResData.stRes.msgIDH = 0x81;
    sResData.stRes.msgIDL = 0x00;
    sResData.stRes.snH = 0U;
    sResData.stRes.snL = 0U;

    //发送Vsync信息
    sVsyncData.stVSync.sync = 0xAA550FF0;
    sVsyncData.stVSync.lenH = 0;
    sVsyncData.stVSync.lenL = VSYNC_DATA_NUM + 4U;
    sVsyncData.stVSync.lenHReverse = ~sVsyncData.stVSync.lenH;
    sVsyncData.stVSync.lenLReverse = ~sVsyncData.stVSync.lenL;
    sVsyncData.stVSync.msgIDH = 0x00;
    sVsyncData.stVSync.msgIDL = 0x02;
    sVsyncData.stVSync.snH = 0U;
    sVsyncData.stVSync.snL = 0U;

    //发送按键值信息
    sKeyValueData.stKeyValue.sync = 0xAA550FF0;
    sKeyValueData.stKeyValue.lenH = 0;
    sKeyValueData.stKeyValue.lenL = KEY_VALUE_DATA_NUM + 4U;
    sKeyValueData.stKeyValue.lenHReverse = ~sKeyValueData.stKeyValue.lenH;
    sKeyValueData.stKeyValue.lenLReverse = ~sKeyValueData.stKeyValue.lenL;
    sKeyValueData.stKeyValue.msgIDH = 0x00;
    sKeyValueData.stKeyValue.msgIDL = 0x03;
    sKeyValueData.stKeyValue.snH = 0U;
    sKeyValueData.stKeyValue.snL = 0U;

    //应答标定数据
    sCalData.stCal.sync = 0xAA550FF0;
    sCalData.stCal.lenH = (EEP_DATA_NUM + 4U) >> 8;
    sCalData.stCal.lenL = (U8)(EEP_DATA_NUM + 4U);
    sCalData.stCal.lenHReverse = ~sCalData.stCal.lenH;
    sCalData.stCal.lenLReverse = ~sCalData.stCal.lenL;
    sCalData.stCal.msgIDH = 0x81;
    sCalData.stCal.msgIDL = 0x01;
    sCalData.stCal.snH = 0U;
    sCalData.stCal.snL = 0U;

    //温度值发送信息
    sTempValue.stTempValue.sync = 0xAA550FF0;
    sTempValue.stTempValue.lenH = 0;
    sTempValue.stTempValue.lenL = TEMP_DATA_NUM + 4U;
    sTempValue.stTempValue.lenHReverse = ~sTempValue.stTempValue.lenH;
    sTempValue.stTempValue.lenLReverse = ~sTempValue.stTempValue.lenL;
    sTempValue.stTempValue.msgIDH = 0x00;
    sTempValue.stTempValue.msgIDL = 0x04;
    sTempValue.stTempValue.snH = 0U;
    sTempValue.stTempValue.snL = 0U;


    crc32_init();
}

static void vcp_uart_tx(U8 *Buf, U32 Len)
{
    U32 start = 0U;

    __disable_irq();

    start = APP_Rx_ptr_in;
    APP_Rx_ptr_in += Len;

    /* To avoid buffer overflow */
    if (APP_Rx_ptr_in >= APP_RX_DATA_SIZE)
    {
        APP_Rx_ptr_in -= APP_RX_DATA_SIZE;
        memcpy(&uart_tx_buffer[start], Buf, APP_RX_DATA_SIZE - start);
        memcpy(&uart_tx_buffer[0], &Buf[APP_RX_DATA_SIZE - start], APP_Rx_ptr_in);
    }
    else
    {
        memcpy(&uart_tx_buffer[start], Buf, Len);
    }

    __enable_irq();
}

void vcp_uart_task(void)
{
    U32 crc = 0U;

    su16TxSn ++;
    sIMUData.stIMU.snH = (U8)(su16TxSn >> 8);
    sIMUData.stIMU.snL = (U8)su16TxSn;

    //计算从mgsID到crc前面部分的数据crc
    crc = crc32_Calculate(&sIMUData.u8IMUData[8], IMU_DATA_NUM + 4U);
    sIMUData.stIMU.crc = RevU32Byte(crc);

    //填充USB发送buf
    vcp_uart_tx(sIMUData.u8IMUData, sizeof(sIMUData));
}

static S16 s16MaxTemp = 0;
static uint8_t bufjiao[] = {0x12,0x34,0x56,0x78};
//发送温度数据
void vcp_send_temp(void)
{
	S16 temp = -1000;
    U32 crc = 0U;
    su16TxSn ++;
    sTempValue.stTempValue.snH = (U8)(su16TxSn >> 8);
    sTempValue.stTempValue.snL = (U8)su16TxSn;

    sTempValue.stTempValue.Reg1 = JBD_ReadReg(JBD_RIGHT, JBD13_G_ADDR,0x02006320) & 0xFFFF;
    sTempValue.stTempValue.Reg2 = JBD_ReadReg(JBD_RIGHT, JBD13_G_ADDR,0x0200611C) & 0x0F;
    sTempValue.stTempValue.Reg3 = JBD_ReadReg(JBD_RIGHT, JBD13_G_ADDR,0x02006750) & 0xFF;
    sTempValue.stTempValue.Reg4 = JBD_ReadReg(JBD_RIGHT, JBD13_G_ADDR,0x0200675C) & 0xFF;

    sTempValue.stTempValue.s16L_R = JBD13_ReadTemperatureSensor(JBD_LEFT, JBD13_R_ADDR);
    sTempValue.stTempValue.s16L_G = JBD13_ReadTemperatureSensor(JBD_LEFT, JBD13_G_ADDR);
    sTempValue.stTempValue.s16L_B = JBD13_ReadTemperatureSensor(JBD_LEFT, JBD13_B_ADDR);
    sTempValue.stTempValue.s16R_R = JBD13_ReadTemperatureSensor(JBD_RIGHT, JBD13_R_ADDR);
    sTempValue.stTempValue.s16R_G = JBD13_ReadTemperatureSensor(JBD_RIGHT, JBD13_G_ADDR);
    sTempValue.stTempValue.s16R_B = JBD13_ReadTemperatureSensor(JBD_RIGHT, JBD13_B_ADDR);

    //计算从mgsID到crc前面部分的数据crc
    crc = crc32_Calculate(&sTempValue.u8Data[8], TEMP_DATA_NUM + 4U);
    sTempValue.stTempValue.crc = RevU32Byte(crc);

    //填充USB发送buf
    vcp_uart_tx(sTempValue.u8Data, sizeof(sTempValue));

    vcp_uart_tx(bufjiao, sizeof(bufjiao));

    if(sTempValue.stTempValue.s16L_R > temp)
    {
    	temp = sTempValue.stTempValue.s16L_R;
    }

    if(sTempValue.stTempValue.s16L_G > temp)
    {
    	temp = sTempValue.stTempValue.s16L_G;
    }

    if(sTempValue.stTempValue.s16L_B > temp)
    {
    	temp = sTempValue.stTempValue.s16L_B;
    }

    if(sTempValue.stTempValue.s16R_R > temp)
    {
    	temp = sTempValue.stTempValue.s16R_R;
    }

    if(sTempValue.stTempValue.s16R_G > temp)
    {
    	temp = sTempValue.stTempValue.s16R_G;
    }

    if(sTempValue.stTempValue.s16R_B > temp)
    {
    	temp = sTempValue.stTempValue.s16R_B;
    }

    s16MaxTemp = temp;


    if(s16MaxTemp > 75)
    {
    	GPIO_ResetPins(EN_AVEE_PORT, EN_AVEE_PIN);
    }
    else if(s16MaxTemp < 45)
    {
    	GPIO_SetPins(EN_AVEE_PORT, EN_AVEE_PIN);
    }

}



//发送Vsync信息
void vcp_send_vsync(void)
{
    U32 crc = 0U;

    if(TRUE == sbSendVsyncFlag)
    {
        sbSendVsyncFlag = FALSE;

        su16TxSn ++;
        sVsyncData.stVSync.snH = (U8)(su16TxSn >> 8);
        sVsyncData.stVSync.snL = (U8)su16TxSn;

        sVsyncData.stVSync.syncTick = su32LT7911_Vsync_tick;

        //计算从mgsID到crc前面部分的数据crc
        crc = crc32_Calculate(&sVsyncData.u8Data[8], VSYNC_DATA_NUM + 4U);
        sVsyncData.stVSync.crc = RevU32Byte(crc);

        //填充USB发送buf
        vcp_uart_tx(sVsyncData.u8Data, sizeof(sVsyncData));
    }
}


//发送KeyValue信息
void vcp_send_KeyValue(void)
{
    U32 crc = 0U;

    if(TRUE == sbSendKeyValueFlag)
    {
        sbSendKeyValueFlag = FALSE;

        su16TxSn ++;
        sKeyValueData.stKeyValue.snH = (U8)(su16TxSn >> 8);
        sKeyValueData.stKeyValue.snL = (U8)su16TxSn;

        sKeyValueData.stKeyValue.keyValue = su32KeyValue;

        su32KeyValue = 0U;

        //计算从mgsID到crc前面部分的数据crc
        crc = crc32_Calculate(&sKeyValueData.u8Data[8], KEY_VALUE_DATA_NUM + 4U);
        sKeyValueData.stKeyValue.crc = RevU32Byte(crc);

        //填充USB发送buf
        vcp_uart_tx(sKeyValueData.u8Data, sizeof(sKeyValueData));
    }
}

//从USB接收数据，存储到uart_rx_buffer环形buf中
void vcp_uart_rx(U8 *Buf, U32 Len)
{
    U32 start = 0U;

    start = su32RxBufIndex_In;
    su32RxBufIndex_In += Len;

    if(su32RxBufIndex_In >= APP_RX_DATA_SIZE)
    {
        su32RxBufIndex_In -= APP_RX_DATA_SIZE;
        memcpy(&uart_rx_buffer[start], Buf, APP_RX_DATA_SIZE - start);
        memcpy(&uart_rx_buffer[0], &Buf[APP_RX_DATA_SIZE - start], su32RxBufIndex_In);
    }
    else
    {
        memcpy(&uart_rx_buffer[start], Buf, Len);
    }
}

bool gbReceiveFlag = FALSE;

void vcp_rx_data_pro(void)
{
    static U8 OutTmp[APP_RX_DATA_SIZE];
    tStUartHeader *req = (tStUartHeader *)&OutTmp[0];
    U32 OutLen = 0U;
    U32 lenTmp = 0U;
    U32 msgLen = 0U;
    U16 msgID = 0U;
    U16 msgSN = 0U;
    U32 crc = 0U;
    U32 crcTmp = 0U;
    U32 u32RxBufIndex_InTmp = 0U;
    S32 s32Ret = 0;

    static U16 su16MsgSN = 0U;
    static U32 su32ErrCnt = 0U;

    //因为su32RxBufIndex_In会在接收中断中被修改，所以取出当前值，后续使用当前值
    u32RxBufIndex_InTmp = su32RxBufIndex_In;

    if(u32RxBufIndex_InTmp > su32RxBufIndex_Out)
    {
        OutLen = u32RxBufIndex_InTmp - su32RxBufIndex_Out;

        memcpy(OutTmp, &uart_rx_buffer[su32RxBufIndex_Out], OutLen);
    }
    else if(u32RxBufIndex_InTmp < su32RxBufIndex_Out)
    {
        lenTmp = APP_RX_DATA_SIZE - su32RxBufIndex_Out;
        OutLen = u32RxBufIndex_InTmp + lenTmp;
        memcpy(OutTmp, &uart_rx_buffer[su32RxBufIndex_Out], lenTmp);
        memcpy(&OutTmp[lenTmp], &uart_rx_buffer[0], u32RxBufIndex_InTmp);
    }
    else
    {
        //没有新数据，直接退出
        return;
    }

    if(OutLen <= 8U)
    {

#ifndef APP_DEBUG
    	if((gbReceiveFlag == FALSE) && ((OutLen == 8) || (OutLen == 7)))
    	{
    		char upgrade[8] ="upgrade";
    		if(0U == strncmp(upgrade, (char*)OutTmp, 7))
    		{
				uint32_t u32Temp = APP_UPGRADE_FLAG;
				FLASH_WriteData(APP_UPGRADE_FLAG_ADDR, (uint8_t *)&u32Temp, 4U);
				//eeprom_writeCalData2((uint8_t *)&u32Temp, 4U);
				SysTick_Delay(1);
				NVIC_SystemReset();
    		}
    	}
#endif
		//数据不全，直接退出
		return;
    }

    //验证sync
    if((OutTmp[0] == 0xF0) && (OutTmp[1] == 0x0F) && (OutTmp[2] == 0x55) && (OutTmp[3] == 0xAA))
    {
    	gbReceiveFlag = TRUE;
        //验证len
        if((OutTmp[4] == (U8)(~OutTmp[6])) && (OutTmp[5] == (U8)(~OutTmp[7])))
        {
            msgLen = (OutTmp[4] << 8) | OutTmp[5];

            if(msgLen + 12U > OutLen)
            {
                //当前msg数据没有接收完全,暂时不取出
                return;
            }
            else if(msgLen + 12U == OutLen)
            {
                su32RxBufIndex_Out = u32RxBufIndex_InTmp; //从uart_rx_buffer取出数据
            }
            else
            {
                //有超过一个msg的数据，只取当前msg长度的数据
                OutLen = msgLen + 12U;
                su32RxBufIndex_Out += OutLen;
                su32RxBufIndex_Out = su32RxBufIndex_Out % APP_RX_DATA_SIZE;
            }
            msgID = (OutTmp[8] << 8) | OutTmp[9];

            msgSN = (OutTmp[10] << 8) | OutTmp[11];

            if(msgSN != su16MsgSN + 1U)
            {
                su32ErrCnt ++;
            }
            su16MsgSN = msgSN;

            crcTmp = ((OutTmp[OutLen - 4] << 24) | (OutTmp[OutLen - 3] << 16) | (OutTmp[OutLen - 2] << 8) | (OutTmp[OutLen - 1]));
            crc = crc32_Calculate(&OutTmp[8], msgLen);
            if((crc !=  crcTmp))
            {
                su32ErrCnt ++; //crc校验失败
                //return;
            }

            switch(msgID)
            {
            case 0x0100:
                //接收标定数据并存储
                if(msgLen - 4U == EEP_DATA_NUM)
                {
                    memcpy(sCalData.stCal.CalData, &OutTmp[Data_Pos], EEP_DATA_NUM); //保存标定数据

                    s32Ret = eeprom_writeCalData(sCalData.stCal.CalData, EEP_DATA_NUM);
                    sResData.stRes.Response = RevU32Byte(s32Ret); //成功
                }
                else
                {
                    sResData.stRes.Response = RevU32Byte(-1); //长度不对
                }

                //应答消息的SN使用请求的SN
                sResData.stRes.snH = OutTmp[10];
                sResData.stRes.snL = OutTmp[11];

                //计算从mgsID到crc前面部分的数据crc
                lenTmp = (sResData.stRes.lenH << 8) | (sResData.stRes.lenL);
                crc = crc32_Calculate(&sResData.u8Data[MsgID_Pos], lenTmp);
                sResData.stRes.crc = RevU32Byte(crc);

                vcp_uart_tx(sResData.u8Data, lenTmp + 12U);
                break;

            case 0x0101:
                //接收请求标定数据，应答标定数据
                s32Ret = eeprom_readCalData(sCalData.stCal.CalData, EEP_DATA_NUM);

                //应答消息的SN使用请求的SN
                sCalData.stCal.snH = OutTmp[10];
                sCalData.stCal.snL = OutTmp[11];

                //计算从mgsID到crc前面部分的数据crc
                lenTmp = (sCalData.stCal.lenH << 8) | (sCalData.stCal.lenL);
                crc = crc32_Calculate(&sCalData.u8Data[MsgID_Pos], lenTmp);
                sCalData.stCal.crc = RevU32Byte(crc);

                vcp_uart_tx(sCalData.u8Data, lenTmp + 12U);
                break;

            case 0x0102: // write reg request
            {
                typedef DeviceRegValue ReqPayloadTp;
                typedef int RespPayloadTp;
                U8 buf[UART_PKT_LEN(sizeof(RespPayloadTp))];
                ReqPayloadTp *reqDt = (ReqPayloadTp *)req->data;
                tStUartHeader *resp = (tStUartHeader *)buf;
                RespPayloadTp *respDt = ((RespPayloadTp *)(resp->data));
                int ret = 0;

                ret = uartI2cWriteReg(reqDt->device, reqDt->reg, reqDt->value);

                resp->sync = MK_BE32(UART_SYNC_CODE);
                setUartDataLen(resp, sizeof(RespPayloadTp));
                resp->msgID = MK_RESP_MSGID(MK_LE16(req->msgID));
                resp->sn = req->sn;
                *respDt = ret;
                addUartCrc(resp);
                vcp_uart_tx((U8 *)resp, UART_PKT_LEN(sizeof(RespPayloadTp)));
            }
            break;

            case 0x0103: // read reg request
            {
                typedef DeviceReg ReqPayloadTp;
                typedef DeviceRegValue RespPayloadTp;
                U8 buf[UART_PKT_LEN(sizeof(RespPayloadTp))];
                tStUartHeader *resp = (tStUartHeader *)buf;
                RespPayloadTp *respDt = ((RespPayloadTp *)(resp->data));
                int ret = 0;
                ReqPayloadTp *reqDt = (ReqPayloadTp *)req->data;
                U32 data;
                ret = uartI2cReadReg(reqDt->device, reqDt->reg, &data);

                resp->sync = MK_BE32(UART_SYNC_CODE);
                setUartDataLen(resp, sizeof(RespPayloadTp));
                resp->msgID = MK_RESP_MSGID(MK_LE16(req->msgID));
                resp->sn = req->sn;
                respDt->device = reqDt->device;
                respDt->reg = reqDt->reg;
                respDt->value = (ret >= 0 ? data : 0xffffffff);
                addUartCrc(resp);
                vcp_uart_tx((U8 *)resp, UART_PKT_LEN(sizeof(RespPayloadTp)));
            }
            break;

            case 0x8001:
                //test 通信测试，回发
                su16TxSn ++;
                sPeriodData.stPeriod.snH = (U8)(su16TxSn >> 8);
                sPeriodData.stPeriod.snL = (U8)su16TxSn;

                memcpy(&sPeriodData.u8PeriodData[Data_Pos], &OutTmp[Data_Pos], msgLen - 4U);

                lenTmp = msgLen; //收多长，发多长的数据
                sPeriodData.stPeriod.lenH = lenTmp >> 8U;
                sPeriodData.stPeriod.lenL = lenTmp;
                sPeriodData.stPeriod.lenHReverse = ~sPeriodData.stPeriod.lenH;
                sPeriodData.stPeriod.lenLReverse = ~sPeriodData.stPeriod.lenL;

                //计算从mgsID到crc前面部分的数据crc
                crc = crc32_Calculate(&sPeriodData.u8PeriodData[MsgID_Pos], lenTmp);
                sPeriodData.stPeriod.crc = RevU32Byte(crc);

                vcp_uart_tx(sPeriodData.u8PeriodData, lenTmp + 12U);
                break;

            default:
                su32ErrCnt++;
                break;
            }
        }
        else
        {
            su32ErrCnt++;
            su32RxBufIndex_Out = u32RxBufIndex_InTmp; //取出数据并丢掉
        }
    }
    else
    {
        su32ErrCnt++;
        su32RxBufIndex_Out = u32RxBufIndex_InTmp; //取出数据并丢掉
    }

}



void LT7911_VSYNC_Irq(void)
{
    sbSendVsyncFlag = TRUE;

    su32LT7911_Vsync_tick = SysTimer_GetCurMs();
}


void Irq_SetKeyValue(U8 value)
{
    sbSendKeyValueFlag = TRUE;

    su32KeyValue = value;
}















