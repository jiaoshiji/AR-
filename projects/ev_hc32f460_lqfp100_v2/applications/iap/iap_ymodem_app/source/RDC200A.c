/*
 * RDC200A.c
 *
 *  Created on: 2024年3月13日
 *      Author: chaoz13
 */


#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "RDC200A.h"


static void RDC200A_WriteReg(U16 RegAddr, U8 data)
{
    static uint8_t tx_buf[3];

    tx_buf[0] = RegAddr >> 8;
    tx_buf[1] = RegAddr;
    tx_buf[2] = data;

    IIC_Master_Send(eIIC_RDC, RDC200A_ADDR, tx_buf, 3); // 发送寄存器地址与数据
}

static U8 RDC200A_ReadReg(U16 RegAddr)
{
    static uint8_t rx_buf[1] = {0};
    static uint8_t tx_buf[2];

    rx_buf[0] = 0; //每次都初始化为0
    tx_buf[0] = RegAddr >> 8;
    tx_buf[1] = RegAddr;

    IIC_Master_Send(eIIC_RDC, RDC200A_ADDR, tx_buf, 2); //发送寄存器地址

    IIC_Master_Receive(eIIC_RDC, RDC200A_ADDR, rx_buf, 1); //读取寄存器数据

    return rx_buf[0];
}

void RDC200A_Init(void)
{
    U16 regTmp = 0U;

    regTmp = RDC200A_ReadReg(0x0C);
    regTmp = RDC200A_ReadReg(0x50);

    //RDC200A_WriteReg(0x0852, 0x00);
    //regTmp = RDC200A_ReadReg(0x50);
    RDC200A_WriteReg(0x05A4, 0x04);
    //RDC200A_WriteReg2(0x05A4, 0x04000000);
}

void RDC200A_Task(void)
{
    static U16 regTmp = 0U;
    regTmp = RDC200A_ReadReg(0x50);

    if(regTmp != 0U)
    {
		regTmp++;
    }
}








