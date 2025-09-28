/*
 * ISL97900.c
 *
 *  Created on: 2024年3月14日
 *      Author: chaoz13
 */



#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "ISL97900.h"
#include "OPT3001.h"

#define BlkLvNum    (8U)

static U8 su8BlkLv = 4;

//配置亮度等级与百分比数组
U8 cu8BlkPercent[BlkLvNum] =
{
	5,
	15,
	25,
    40,
    55,
    70,
    85,
    100
};

////配置亮度等级与百分比数组
//U8 cu8AutoBlkPercent[8] =
//{
//	5,
//	15,
//	25,
//    40,
//    55,
//    70,
//    85,
//    100
//};


static U8 su8BlkMode = 0; //0:Auto环境光自动控制  1：锁定当前亮度值
void KEY2_IrqCallback(void)
{

	su8BlkMode = 1- su8BlkMode;
//	su8BlkLv ++;
//
//    if(su8BlkLv >= BlkLvNum)
//    {
//    	su8BlkLv = 0U;
//    }

}

void KEY3_IrqCallback(void)
{
	su8BlkMode = 1- su8BlkMode;
//    if(su8BlkLv > 0U)
//    {
//    	su8BlkLv --;
//    }

}


U8 Getsu8BlkLv(void)
{
	return su8BlkLv;
}

U8 GetBlkPercent(void)
{
	static U8 su8Ret = 0;

	if(su8BlkMode == 0)
	{
		su8Ret = OPT3001_GetCurAutoBlkPersent();
	}
	else
	{
		//使用之前的值
	}
    return su8Ret;
}



