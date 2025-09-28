/*
 * VCNL4030.c
 *
 *  Created on: 2024年3月12日
 *      Author: chaoz13
 */

#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "VCNL4030.h"


static U8 su8IsGlassWear = FALSE;
static U16 su16PSHighLimit = 250U;
static U16 su16PSLowLimit = 150U;



static void VCNL4030_WriteReg(U8 RegAddr, U16 data)
{
    static uint8_t tx_buf[3];

    tx_buf[0] = RegAddr;
    tx_buf[1] = data;
    tx_buf[2] = data >> 8;

    IIC_Master_Send(eIIC_OPT_VCNL, VCNL4030_ADDR, tx_buf, 3); // 发送寄存器地址与数据
}

static U16 VCNL4030_ReadReg(U8 RegAddr)
{
    U16 ret = 0;
    static uint8_t rx_buf[2] = {0};
    static uint8_t tx_buf[1];

    rx_buf[0] = 0; //每次都初始化为0
    rx_buf[1] = 0; //每次都初始化为0
    tx_buf[0] = RegAddr;

    IIC_Master_Send(eIIC_OPT_VCNL, VCNL4030_ADDR, tx_buf, 1); //发送寄存器地址

    IIC_Master_Receive(eIIC_OPT_VCNL, VCNL4030_ADDR, rx_buf, 2); //读取寄存器数据

    ret = (U16)rx_buf[0] | ((U16)rx_buf[1] << 8);

    return ret;
}

void VCNL4030_Init(void)
{
    U16 regTmp = 0U;

    regTmp = VCNL4030_ReadReg(0x0E);    //设备ID 0x80

    VCNL4030_WriteReg(0x06, su16PSLowLimit);   //离开阈值
    VCNL4030_WriteReg(0x07, su16PSHighLimit); //接近阈值
    VCNL4030_WriteReg(0x03, 0x0100); //PS_INT:(0 : 1) = trigger by closing  PS_SD:PS power on
    VCNL4030_WriteReg(0x04, 0x02); //PS_MS = 1,配置为逻辑输出电平模式，接近时中断脚输出低电平，离开时输出高电平
}

void VCNL4030_Task(void)
{
    U16 regTmp = 0U;

    //regTmp = VCNL4030_ReadReg(0x08);
}

void VCNL4030_IRQ_Cbk(void)
{
    U16 regTmp = 0U;

    regTmp = VCNL4030_ReadReg(0x08);

    if(regTmp >= su16PSHighLimit)
    {
        su8IsGlassWear = TRUE;
    }
    else if(regTmp <= su16PSLowLimit)
    {
        su8IsGlassWear = FALSE;
    }
    else
    {
        //保持
    }
}

U8 IsGalssWearing(void)
{
    return su8IsGlassWear;
}










