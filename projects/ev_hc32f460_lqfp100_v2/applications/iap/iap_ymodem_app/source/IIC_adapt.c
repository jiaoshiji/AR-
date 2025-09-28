/*
 * IIC_adapt.c
 *
 *  Created on: 2023年6月15日
 *      Author: 14140
 */
#include "hc32_ll_def.h"
#include "IIC_adapt.h"
#include "hc32_ll_fcg.h"
#include "hc32_ll_i2c.h"
#include "hc32_ll_gpio.h"
#include "drc_IIC.h"

#define I2C_BAUDRATE_100K                     (100000UL)
#define I2C_BAUDRATE_400K                     (400000UL)
#define BSP_I2C_TIMEOUT                  (0x40000U)

#define I2C1_GPIO_SDA_FUNC               (GPIO_FUNC_48) //Grp1
#define I2C1_GPIO_SCL_FUNC               (GPIO_FUNC_49) //Grp1
#define I2C2_GPIO_SDA_FUNC               (GPIO_FUNC_50) //Grp1
#define I2C2_GPIO_SCL_FUNC               (GPIO_FUNC_51) //Grp1
#define I2C3_GPIO_SDA_FUNC               (GPIO_FUNC_48) //Grp2
#define I2C3_GPIO_SCL_FUNC               (GPIO_FUNC_49) //Grp2
/**
 * @brief  Initialize the I2C peripheral for master
 * @param  None
 * @retval int32_t:
 *            - LL_OK:                  Success
 *            - LL_ERR_INVD_PARAM:      Invalid parameter
 */
static int32_t Master_Initialize(CM_I2C_TypeDef * pCM)
{
    int32_t i32Ret;
    stc_i2c_init_t stcI2cInit;
    float32_t fErr;
    uint32_t baudrate = I2C_BAUDRATE_100K;

    if(pCM == CM_I2C2)
    {
        //baudrate = I2C_BAUDRATE_400K;
        baudrate = I2C_BAUDRATE_100K;
    }

    I2C_DeInit(pCM);

    (void)I2C_StructInit(&stcI2cInit);
#if 0
    stcI2cInit.u32ClockDiv = I2C_BAUDRATE_400K / baudrate;
    stcI2cInit.u32Baudrate = baudrate;
    stcI2cInit.u32SclTime = 3UL;
#else
    uint32_t I2cSrcClk;
    uint32_t I2cClkDiv;
    uint32_t I2cClkDivReg;

    I2cSrcClk = I2C_SRC_CLK;
    I2cClkDiv = I2cSrcClk / baudrate / I2C_WIDTH_MAX_IMME;
    for (I2cClkDivReg = I2C_CLK_DIV1; I2cClkDivReg <= I2C_CLK_DIV128; I2cClkDivReg++) {
        if (I2cClkDiv < (1UL << I2cClkDivReg)) {
            break;
        }
    }

    stcI2cInit.u32Baudrate = baudrate;
    stcI2cInit.u32SclTime  = 250UL * I2cSrcClk / 1000000000UL;  /* SCL time is about 250nS in EVB board */
    stcI2cInit.u32ClockDiv = I2cClkDivReg;
#endif
    i32Ret = I2C_Init(pCM, &stcI2cInit, &fErr);

    if (LL_OK == i32Ret)
    {
        I2C_BusWaitCmd(pCM, ENABLE);
        I2C_Cmd(pCM, ENABLE);
    }

    return i32Ret;
}

void IIC_Init(void)
{
    stc_gpio_init_t stcGpioInit;
    /* Configuration I2C GPIO */
    (void)GPIO_StructInit(&stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_01, &stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_02, &stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_03, &stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_04, &stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_05, &stcGpioInit);
    (void)GPIO_Init(GPIO_PORT_A, GPIO_PIN_06, &stcGpioInit);

    /* Initialize I2C port*/
    //GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_01, I2C1_GPIO_SDA_FUNC); //PA 1/2  连接RDC
    //GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_02, I2C1_GPIO_SCL_FUNC);

//    GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_03, I2C2_GPIO_SCL_FUNC);//PA 3/4  连接IMU
//    GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_04, I2C2_GPIO_SDA_FUNC);

    //GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_05, I2C3_GPIO_SCL_FUNC); //PA 5/6 连接环境光、接近传感器，但是不支持Grp2的I2C 3
    //GPIO_SetFunc(GPIO_PORT_A, GPIO_PIN_06, I2C3_GPIO_SDA_FUNC);

    /* Enable I2C Peripheral*/
    //FCG_Fcg1PeriphClockCmd(FCG1_PERIPH_I2C1, ENABLE);
    //FCG_Fcg1PeriphClockCmd(FCG1_PERIPH_I2C2, ENABLE);
    //FCG_Fcg1PeriphClockCmd(FCG1_PERIPH_I2C3, ENABLE);

    /* Initialize I2C peripheral and enable function*/
    //Master_Initialize(CM_I2C1);
    //Master_Initialize(CM_I2C2); //IMU使用较大波特率，手册写是1M Hz，不确定是否向下兼容，MCU最大只能400K
    //Master_Initialize(CM_I2C3);

    //模拟IIC初始化
    iic1_gpio_init();
    iic2_gpio_init();
    iic3_gpio_init();
}

uint32_t g_su32JBDRightErrCnt = 0U;
uint32_t g_su32JBDLeftErrCnt = 0U;
uint32_t g_su32ErrCnt = 0U;
uint32_t g_su32ErrCnt2 = 0U;
static int32_t su32Err3 = 0U;
static int32_t su32Err4 = 0U;
void IIC_ReInit(CM_I2C_TypeDef* I2Cx)
{
	//g_su32ErrCnt++;
	//I2C_DeInit(I2Cx);

	if(I2Cx == CM_I2C2)
	{
	    g_su32ErrCnt2++;
	}
	else
	{
	    //g_su32ErrCnt2++;
	}

	Master_Initialize(I2Cx);
}

void IIC_Master_Send(tIIC_Chnl chnl, uint8_t adr, uint8_t * const tx_buf, uint16_t tx_num)
{
    int32_t i32Ret = 0;
    CM_I2C_TypeDef* I2Cx;

    switch(chnl)
    {
    case eIIC_RDC:
        I2Cx = CM_I2C1;
        //模拟IIC  右JBD
        IIC1_Master_Send(adr << 1, tx_buf, tx_num);
        return;
        break;
    case eIIC_IMU:
        I2Cx = CM_I2C2;
        //模拟IIC 左JBD
        IIC2_Master_Send(adr << 1, tx_buf, tx_num);
        return;
        break;
    case eIIC_OPT_VCNL:
        I2Cx = CM_I2C1;
        //模拟IIC
        IIC3_Master_Send(adr << 1, tx_buf, tx_num);
        return;
        break;

    default:
        I2Cx = CM_I2C1;
        break;
    }

    I2C_SWResetCmd(I2Cx, ENABLE);
    I2C_SWResetCmd(I2Cx, DISABLE);

    i32Ret = I2C_Start(I2Cx, BSP_I2C_TIMEOUT);
    if (LL_OK == i32Ret)
    {
        i32Ret = I2C_TransAddr(I2Cx, adr, I2C_DIR_TX, BSP_I2C_TIMEOUT);

        if (LL_OK == i32Ret)
        {
            i32Ret = I2C_TransData(I2Cx, tx_buf, tx_num, BSP_I2C_TIMEOUT);
        }
        else
        {
            su32Err3++;
        }
    }
    else
    {
        su32Err4++;
    }

    //写寄存器操作，需要stop位,如果tx_num等于1，说明是读寄存器操作，不发送stop位
    if(tx_num > 1U)
    {
        i32Ret = I2C_Stop(I2Cx, BSP_I2C_TIMEOUT);
    }

    if(i32Ret != LL_OK)
    {
        IIC_ReInit(I2Cx);
    }

}


void IIC_Master_Receive(tIIC_Chnl chnl, uint8_t adr, uint8_t * const rx_buf, uint16_t rx_num)
{
    int32_t i32Ret;
    CM_I2C_TypeDef* I2Cx;
    static int32_t su32Err = 0U;
    static int32_t su32Err2 = 0U;

    switch(chnl)
    {
    case eIIC_RDC:
        I2Cx = CM_I2C1;
        //模拟IIC
        IIC1_Master_Receive(adr << 1, rx_buf, rx_num);
        return;
        break;
    case eIIC_IMU:
        I2Cx = CM_I2C2;
        //模拟IIC
        IIC2_Master_Receive(adr << 1, rx_buf, rx_num);
        return;
        break;
    case eIIC_OPT_VCNL:
        I2Cx = CM_I2C1;
        //模拟IIC
        IIC3_Master_Receive(adr << 1, rx_buf, rx_num);
        return;
        break;

    default:
        I2Cx = CM_I2C1;
        break;
    }

    i32Ret = I2C_Restart(I2Cx, BSP_I2C_TIMEOUT);
    if (LL_OK == i32Ret)
    {
        if (1UL == rx_num)
        {
            I2C_AckConfig(I2Cx, I2C_NACK);
        }

        i32Ret = I2C_TransAddr(I2Cx, adr, I2C_DIR_RX, BSP_I2C_TIMEOUT);
        if (LL_OK == i32Ret)
        {
            i32Ret = I2C_MasterReceiveDataAndStop(I2Cx, rx_buf, rx_num, BSP_I2C_TIMEOUT);
        }
        else
        {
            su32Err++;
        }
        I2C_AckConfig(I2Cx, I2C_ACK);
    }
    else
    {
        su32Err2++;
    }

    if (LL_OK != i32Ret)
    {
        i32Ret = I2C_Stop(I2Cx, BSP_I2C_TIMEOUT);
    }

    if(i32Ret != LL_OK)
    {
        IIC_ReInit(I2Cx);
    }
}

//读寄存器的写地址操作，不发送stop位
void IIC_Master_SendRead(tIIC_Chnl chnl, uint8_t adr, uint8_t * const tx_buf, uint16_t tx_num)
{
    int32_t i32Ret = 0;
    CM_I2C_TypeDef* I2Cx;

    switch(chnl)
    {
    case eIIC_RDC:
        I2Cx = CM_I2C1;
        break;
    case eIIC_IMU:
        I2Cx = CM_I2C2;
        break;
    case eIIC_OPT_VCNL:
        I2Cx = CM_I2C3;
        break;

    default:
        I2Cx = CM_I2C1;
        break;
    }


    I2C_SWResetCmd(I2Cx, ENABLE);
    I2C_SWResetCmd(I2Cx, DISABLE);

    i32Ret = I2C_Start(I2Cx, BSP_I2C_TIMEOUT);
    if (LL_OK == i32Ret)
    {
        i32Ret = I2C_TransAddr(I2Cx, adr, I2C_DIR_TX, BSP_I2C_TIMEOUT);

        if (LL_OK == i32Ret)
        {
            i32Ret = I2C_TransData(I2Cx, tx_buf, tx_num, BSP_I2C_TIMEOUT);
        }
    }

    if(i32Ret != LL_OK)
    {
        IIC_ReInit(I2Cx);
    }

}

