/**
 *******************************************************************************
 * @file  intc/intc_extint_key/source/main.c
 * @brief Main program EXTINT_KEY for the Device Driver Library.
 @verbatim
   Change Logs:
   Date             Author          Notes
   2022-03-31       CDT             First version
 @endverbatim
 *******************************************************************************
 * Copyright (C) 2022-2023, Xiaohua Semiconductor Co., Ltd. All rights reserved.
 *
 * This software component is licensed by XHSC under BSD 3-Clause license
 * (the "License"); You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                    opensource.org/licenses/BSD-3-Clause
 *
 *******************************************************************************
 */

/*******************************************************************************
 * Include files
 ******************************************************************************/
#include "main.h"
#include "IIC_adapt.h"
#include "userdefine.h"
#include "ICM_42688.h"
#include "sys_timer.h"
#include "usb_app.h"
#include "VCNL4030.h"
#include "RDC200A.h"
#include "OPT3001.h"
#include "ISL97900.h"
#include "ECCtrl.h"
#include "vcp_uart.h"
#include "eeprom.h"
#include "JBD13VGA.h"
#include "SPI_shijij.h"
#include "hc32_ll_spi.h"
#include "w25qxx.h"

/**
 * @addtogroup HC32F460_DDL_Examples
 * @{
 */

/**
 * @addtogroup EXTINT_KEY
 * @{
 */

/*******************************************************************************
 * Local type definitions ('typedef')
 ******************************************************************************/
typedef struct {
    uint8_t port;
    uint16_t pin;
    uint16_t u16PinDir;
} BSP_Port_Pin;



typedef struct {
    uint8_t      port;
    uint16_t     pin;
    uint32_t     u32Edge;
    uint32_t     u32Ch;
    en_int_src_t enIntSrc;
    IRQn_Type    irq;
    func_ptr_t   callback;
} BSP_ExtInt_Config;

/*******************************************************************************
 * Local pre-processor symbols/macros ('#define')
 ******************************************************************************/


//#define ALS_INT_PORT     (GPIO_PORT_A)
//#define ALS_INT_PIN      (GPIO_PIN_00)
#define R_ERR_FLAG_PORT     (GPIO_PORT_A)
#define R_ERR_FLAG_PIN      (GPIO_PIN_00)
#define TEST_OUT_PORT     (GPIO_PORT_A)
#define TEST_OUT_PIN      (GPIO_PIN_07)
#define L_ERR_FLAG_PORT     (GPIO_PORT_B)
#define L_ERR_FLAG_PIN      (GPIO_PIN_00)
#define KEY3_PORT     (GPIO_PORT_B)
#define KEY3_PIN      (GPIO_PIN_01)
#define KEY2_PORT     (GPIO_PORT_B)
#define KEY2_PIN      (GPIO_PIN_02)
#define KEY1_PORT     (GPIO_PORT_B)
#define KEY1_PIN      (GPIO_PIN_10)
#define LED_FSIN_PORT     (GPIO_PORT_B)
#define LED_FSIN_PIN      (GPIO_PIN_13)
#define LT7911_VSYNC_PORT     (GPIO_PORT_B)
#define LT7911_VSYNC_PIN      (GPIO_PIN_14)
//#define _PORT     (GPIO_PORT_)
//#define _PIN      (GPIO_PIN_0)
//#define _PORT     (GPIO_PORT_)
//#define _PIN      (GPIO_PIN_0)


#define EXTINT_NUM  (2U)
#define GPIO_NUM    (9U)


/*******************************************************************************
 * Global variable definitions (declared in header file with 'extern')
 ******************************************************************************/

/*******************************************************************************
 * Local function prototypes ('static')
 ******************************************************************************/

static void EXTINT_KEY_IrqCallback(void);


/*******************************************************************************
 * Local variable definitions ('static')
 ******************************************************************************/

static const BSP_Port_Pin BSP_GPIO_PORT_PIN[GPIO_NUM] =
{
    //{ RDC_BOOT_PORT, RDC_BOOT_PIN, PIN_DIR_IN },
    { EN_AVEE_PORT, EN_AVEE_PIN, PIN_DIR_OUT },
    { EN_AVDD_PORT, EN_AVDD_PIN, PIN_DIR_OUT },
    { EN_1V8_PORT, EN_1V8_PIN, PIN_DIR_OUT },
    { LED_FSIN_PORT, LED_FSIN_PIN, PIN_DIR_OUT },
	{ GPIO_PORT_B, GPIO_PIN_08, PIN_DIR_OUT },
	{ GPIO_PORT_B, GPIO_PIN_09, PIN_DIR_OUT },
	{ GPIO_PORT_A, GPIO_PIN_07, PIN_DIR_OUT },
	{ GPIO_PORT_A, GPIO_PIN_00, PIN_DIR_OUT },
    { GPIO_PORT_B, GPIO_PIN_01, PIN_DIR_OUT },
};

static const BSP_ExtInt_Config ExtIntCfg[EXTINT_NUM] = {
//    {R_ERR_FLAG_PORT, R_ERR_FLAG_PIN, EXTINT_TRIG_BOTH, EXTINT_CH00, INT_SRC_PORT_EIRQ0, INT000_IRQn, EXTINT_KEY_IrqCallback},
    //{L_ERR_FLAG_PORT, L_ERR_FLAG_PIN, EXTINT_TRIG_FALLING, EXTINT_CH00, INT_SRC_PORT_EIRQ0, INT002_IRQn, EXTINT_KEY_IrqCallback},
    //{KEY3_PORT, KEY3_PIN, EXTINT_TRIG_FALLING, EXTINT_CH01, INT_SRC_PORT_EIRQ1, INT003_IRQn, EXTINT_KEY_IrqCallback},
    {KEY2_PORT, KEY2_PIN, EXTINT_TRIG_FALLING, EXTINT_CH02, INT_SRC_PORT_EIRQ2, INT004_IRQn, EXTINT_KEY_IrqCallback},
    {KEY1_PORT, KEY1_PIN, EXTINT_TRIG_FALLING, EXTINT_CH10, INT_SRC_PORT_EIRQ10, INT005_IRQn, EXTINT_KEY_IrqCallback},
    //{LT7911_VSYNC_PORT, LT7911_VSYNC_PIN, EXTINT_TRIG_RISING, EXTINT_CH14, INT_SRC_PORT_EIRQ14, INT008_IRQn, EXTINT_KEY_IrqCallback},
};

/*******************************************************************************
 * Function implementation - global ('extern') and local ('static')
 ******************************************************************************/

/**
 * @brief  SysTick interrupt handler function.
 * @param  None
 * @retval None
 */
void SysTick_Handler(void)
{
    SysTick_IncTick();

    __DSB();  /* Arm Errata 838869 */

    GptConfiguration_1ms();
}

/**
 * @brief  KEY10(K10) External interrupt Ch.1 callback function
 *         IRQ No.1 in Global IRQ entry No.0~31 is used for EXTINT1
 * @param  None
 * @retval None
 */
static void EXTINT_KEY_IrqCallback(void)
{
    if (SET == EXTINT_GetExtIntStatus(EXTINT_CH01))
    {
        Irq_SetKeyValue(3);
        KEY3_IrqCallback();	//亮度-
        EXTINT_ClearExtIntStatus(EXTINT_CH01);
    }

    if (SET == EXTINT_GetExtIntStatus(EXTINT_CH02))
    {
        Irq_SetKeyValue(2);
        KEY2_IrqCallback(); //亮度+
        EXTINT_ClearExtIntStatus(EXTINT_CH02);
    }

    if (SET == EXTINT_GetExtIntStatus(EXTINT_CH10))
    {
        Irq_SetKeyValue(1);
        KEY1_IrqCallback(); //EC
        EXTINT_ClearExtIntStatus(EXTINT_CH10);
    }

    if (SET == EXTINT_GetExtIntStatus(EXTINT_CH00))
    {
        VCNL4030_IRQ_Cbk();
        //LIGHT_INT
        EXTINT_ClearExtIntStatus(EXTINT_CH00);
    }

    if (SET == EXTINT_GetExtIntStatus(EXTINT_CH14))
    {
        //LT7911_VSYNC
        LT7911_VSYNC_Irq();
        EXTINT_ClearExtIntStatus(EXTINT_CH14);
    }
}



//外部中断初始化
static void BSP_EXTINT_Init(void)
{
    uint8_t i;
    stc_extint_init_t stcExtIntInit;
    stc_irq_signin_config_t stcIrqSignConfig;
    stc_gpio_init_t stcGpioInit;
    const BSP_ExtInt_Config* pExtCfg;

    (void)GPIO_StructInit(&stcGpioInit);
    stcGpioInit.u16ExtInt = PIN_EXTINT_ON;
    stcGpioInit.u16PullUp = PIN_PU_ON;

    for (i = 0U; i < EXTINT_NUM; i++)
    {
        pExtCfg = &ExtIntCfg[i];

        /* GPIO config */
        (void)GPIO_Init(pExtCfg->port, pExtCfg->pin, &stcGpioInit);

        /* ExtInt config */
        (void)EXTINT_StructInit(&stcExtIntInit);
        stcExtIntInit.u32Filter      = EXTINT_FILTER_ON;
        stcExtIntInit.u32FilterClock = EXTINT_FCLK_DIV8;
        stcExtIntInit.u32Edge = pExtCfg->u32Edge;
        (void)EXTINT_Init(pExtCfg->u32Ch, &stcExtIntInit);

        /* IRQ sign-in */
        stcIrqSignConfig.enIntSrc = pExtCfg->enIntSrc;
        stcIrqSignConfig.enIRQn   = pExtCfg->irq;
        stcIrqSignConfig.pfnCallback = pExtCfg->callback;
        (void)INTC_IrqSignIn(&stcIrqSignConfig);

        /* NVIC config */
        NVIC_ClearPendingIRQ(stcIrqSignConfig.enIRQn);
        NVIC_SetPriority(stcIrqSignConfig.enIRQn, DDL_IRQ_PRIO_DEFAULT);
        NVIC_EnableIRQ(stcIrqSignConfig.enIRQn);
    }

}



void GPIO_Out_Init(void)
{
    uint8_t i;
    stc_gpio_init_t stcGpioInit;

    /* configuration structure initialization */
    (void)GPIO_StructInit(&stcGpioInit);

    /* Initialize pin */
    for (i = 0U; i < GPIO_NUM; i++)
    {
        stcGpioInit.u16PinDir = BSP_GPIO_PORT_PIN[i].u16PinDir;
        (void)GPIO_Init(BSP_GPIO_PORT_PIN[i].port, BSP_GPIO_PORT_PIN[i].pin, &stcGpioInit);
    }

    //EC镜暂时拉高，不输出，等后面PWM初始化
    stcGpioInit.u16PinDir = PIN_DIR_OUT;
    GPIO_Init(5, 4, &stcGpioInit);
    GPIO_SetPins(5, 4);

    //GPIO_ResetPins(LED_FSIN_PORT,   LED_FSIN_PIN); //LED使能,低使能
    GPIO_SetPins(LED_FSIN_PORT,   LED_FSIN_PIN); //LED使能,高使能

//    i = GPIO_ReadInputPins(GPIO_PORT_A,GPIO_PIN_03);
//    i = GPIO_ReadInputPins(GPIO_PORT_A,GPIO_PIN_03);
//    i = GPIO_ReadInputPins(GPIO_PORT_A,GPIO_PIN_03);
//    i = GPIO_ReadInputPins(GPIO_PORT_A,GPIO_PIN_03);

//    //JBD有硬件上拉，上电先拉低
//    GPIO_ResetPins(EN_1V8_PORT, EN_1V8_PIN);
//    GPIO_ResetPins(EN_AVDD_PORT, EN_AVDD_PIN);
//    GPIO_ResetPins(EN_AVEE_PORT, EN_AVEE_PIN);
//
//    DDL_DelayMS(500);


    GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_08);

	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_09);
//	GPIO_SetPins(EN_AVDD_PORT, EN_AVDD_PIN);

}

uint32_t temp=0;
/**
 * @brief  Main function of EXTINT project
 * @param  None
 * @retval int32_t return value, if needed
 */
int main(void)
{
    /* Register write enable for some required peripherals. */
    LL_PERIPH_WE(LL_PERIPH_EFM | LL_PERIPH_FCG | LL_PERIPH_GPIO | LL_PERIPH_PWC_CLK_RMU | LL_PERIPH_SRAM);
    /* BSP Clock initialize */
    BSP_CLK_Init();

    /* SysTick configuration 配置系统tick 1ms*/
    (void)SysTick_Init(1000U);

    GPIO_Out_Init();

//    GPIO_ResetPins(EN_AVEE_PORT, EN_AVEE_PIN);

//    Spi_Config();
    BSP_W25QXX_Init();
//    GPIO_SetPins(EN_AVEE_PORT, EN_AVEE_PIN);

  	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_07);
  	GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_00);

//    GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_07);//
	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_01);//

//	GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_00);

    GPIO_ResetPins(GPIO_PORT_B,GPIO_PIN_08);
  	GPIO_ResetPins(GPIO_PORT_B,GPIO_PIN_09);
  	SysTimer_DelayMs(1);
  	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_08);
  	GPIO_SetPins(GPIO_PORT_B,GPIO_PIN_09);



    //外部中断初始化
    BSP_EXTINT_Init();

    IIC_Init();

    PWM_Init();
    vpc_uart_init();
    usb_app_init();

//    eeprom_init();
    uint32_t jedec_id = 0;
    SysTick_Delay(200U);
    /* Register write protected for some required peripherals. */
    LL_PERIPH_WP(LL_PERIPH_EFM | LL_PERIPH_FCG | LL_PERIPH_GPIO | LL_PERIPH_PWC_CLK_RMU | LL_PERIPH_SRAM);

#if(USE_IMU == 1)
    ICM_INIT();
#endif

    OPT3001_Init();
//    VCNL4030_Init();

//    SysTick_Delay(100U);
//    ISL97900_Init();
//    SysTick_Delay(100U);

//    SysTick_Delay(1000U);
//    RDC200A_Init();

    GPIO_SetPins(EN_AVEE_PORT, EN_AVEE_PIN);

    JBD13_Init();

//    uint8_t buffer[]="12345";
    for(;;)
    {
        if(Gpt_1msFlag == TRUE)
        {
            Gpt_1msFlag = FALSE;

#if(USE_IMU == 1)
            ICM_Task();
            vcp_uart_task();
#endif
        }

        if(Gpt_100msFlag == TRUE)
        {
            Gpt_100msFlag = FALSE;
//            OPT3001_Task(); //环境光数据读取
//            shijij_test();
//            (void)w25qxx_read_id();
//            jedec_id = w25qxx_read_jedec_id();
//            spi_single_transaction();
//            Test_GetRam();
//             temp = (uint32_t)JBD13_ReadReg_32(0x200c24);
        }

        if(Gpt_1000msFlag == TRUE)
        {
            Gpt_1000msFlag = FALSE;

//            Test_GetFLash();
//            Test_GetRam();
//            ISL97900_Task();
//            RDC200A_Task();
            vcp_send_temp(); //发送温度数据
//            JBD13_Task();
//            JBD13_jiao_read();
        }
//        GPIO_ResetPins(GPIO_PORT_A,GPIO_PIN_00);
//		SysTimer_DelayMs(1);
//		GPIO_SetPins(GPIO_PORT_A,GPIO_PIN_00);

        vcp_send_vsync();
        vcp_send_KeyValue();
        vcp_rx_data_pro();
    }

    return 0;
}

/**
 * @}
 */

/**
 * @}
 */

/*******************************************************************************
 * EOF (not truncated)
 ******************************************************************************/
