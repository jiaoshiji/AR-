/*
 * OPT3001.c
 *
 *  Created on: 2024年3月13日
 *      Author: chaoz13
 */

#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "OPT3001.h"

#define RegBit_CRF  (7U)
#define RegBit_OVF  (8U)
#define SAMPLE_CNT  (2U)
#define LUX_LVL_NUM	(8U)

const float cLuxCfg[LUX_LVL_NUM][3] =
{
    {    0,    15, 5  },
    {   10,    50, 15 },
    {   40,   100, 25 },
    {   85,   220, 40 },
    {  200,   500, 55 },
    {  450,  1000, 70 },
    {  900,  2000, 85 },
    { 1800, 90000, 100},
};

static U8 su8CurLuxLv = LUX_LVL_NUM/2;
static U8 su8Index = 0U;
static bool sbBufFull = FALSE;
static float sfAveLuxBuf[SAMPLE_CNT] = {250,250}; //单位 lux

static void OPT3001_WriteReg(U8 RegAddr, U16 data)
{
    static uint8_t tx_buf[3];

    tx_buf[0] = RegAddr;
    tx_buf[1] = data >> 8;
    tx_buf[2] = data;

    IIC_Master_Send(eIIC_OPT_VCNL, OPT3001_ADDR, tx_buf, 3); // 发送寄存器地址与数据
}

static U16 OPT3001_ReadReg(U8 RegAddr)
{
    U16 ret = 0;
    static uint8_t rx_buf[2] = {0};
    static uint8_t tx_buf[1];

    rx_buf[0] = 0; //每次都初始化为0
    rx_buf[1] = 0; //每次都初始化为0
    tx_buf[0] = RegAddr;

    IIC_Master_Send(eIIC_OPT_VCNL, OPT3001_ADDR, tx_buf, 1); //发送寄存器地址

    IIC_Master_Receive(eIIC_OPT_VCNL, OPT3001_ADDR, rx_buf, 2); //读取寄存器数据

    ret = (U16)rx_buf[1] | ((U16)rx_buf[0] << 8);

    return ret;
}

void OPT3001_Init(void)
{
    U16 regTmp = 0U;

    regTmp = OPT3001_ReadReg(0x7F); //device ID 3001

    OPT3001_WriteReg(0x01, 0xCC10);   //配置为自动满量程模式，800ms采样一次，连续采样

}


//800ms采样一次
void OPT3001_Task(void)
{
    U16 regCfg = 0U;
    U16 regRet = 0U;
    U32 LSBBit = 0U;
    float fLSB_Size = 0;
    static U32 succ =0;
    static U32 fail =0;
    static float sfAvgLux = 0;

    regCfg = OPT3001_ReadReg(0x01);

    //判断数据是否采样结束且数据没有超出量程
    if(((regCfg & (1 << RegBit_CRF)) != 0U) && ((regCfg & (1 << RegBit_OVF)) == 0U))
    {
        regRet = OPT3001_ReadReg(0x00); //读取结果寄存器

        //计算自动量程下的LSB
        LSBBit = regRet >> 12;
        LSBBit = (1 << LSBBit);
        fLSB_Size = 0.01 * LSBBit;

        //计算最终采样结果
        sfAveLuxBuf[su8Index] = (regRet & 0x0FFF) * fLSB_Size;
        sfAvgLux = sfAveLuxBuf[su8Index];

#if 0 //不使用滤波
        su8Index++;
        if(su8Index >= SAMPLE_CNT)
        {
            su8Index = 0U;
            sbBufFull = TRUE;
        }

		if(sbBufFull)
		{
			sfAvgLux = OPT3001_ReadLux();
		}
		else
		{
			sfAvgLux = sfAveLuxBuf[su8Index - 1];
		}
#endif
		if((sfAvgLux >= cLuxCfg[su8CurLuxLv][0]) && (sfAvgLux < cLuxCfg[su8CurLuxLv][1]))
		{
			// 处于当前亮度等级
			//su8CurLuxLv = su8CurLuxLv;
		}
		else
		{
			//循环查找所处的等级
			for(U8 i = 0; i < LUX_LVL_NUM; i++)
			{
				if((sfAvgLux >= cLuxCfg[i][0]) && (sfAvgLux < cLuxCfg[i][1]))
				{
					su8CurLuxLv = i;
					break;
				}
			}
		}
        succ++;
    }
    else
    {
        fail++;
    }
}

//获取当前环境光等级
U8 OPT3001_GetCurLuxLv(void)
{
    return su8CurLuxLv;
}

//获取当前根据环境光自动适配的亮度百分比
U8 OPT3001_GetCurAutoBlkPersent(void)
{
	return (U8)cLuxCfg[su8CurLuxLv][2];
}

//获取环境光滤波平均值
float OPT3001_ReadLux(void)
{
    float fRet = 0;
    float sum = 0;
    U8 i;

	// 计算 sfAveLuxBuf 的平均值
	for(i = 0; i < SAMPLE_CNT; i++)
	{
		sum += sfAveLuxBuf[i];
	}
	fRet = sum / SAMPLE_CNT;

    return fRet;
}







