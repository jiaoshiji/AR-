/*
 * ECCtrl.c
 *
 *  Created on: 2024年3月14日
 *      Author: chaoz13
 */


#include "hc32_ll.h"
#include "userdefine.h"
#include "hc32_ll_utility.h"
#include "ECCtrl.h"


#define TMRA_UNIT                       (CM_TMRA_4)
#define TMRA_PERIPH_CLK                 (FCG2_PERIPH_TMRA_4)
#define TMRA_PWM_CH                     (TMRA_CH7)

#define TMRA_PWM_PORT                   (GPIO_PORT_H)
#define TMRA_PWM_PIN                    (GPIO_PIN_02)
#define TMRA_PWM_PIN_FUNC               (GPIO_FUNC_4)

#define TMRA_PERIOD_VAL                 (2000 - 1)//时钟为100M Hz，2000对应频率为50K Hz
#define TMRA_PWM_CMP_VAL                (TMRA_PERIOD_VAL - 1)


#define CTRL_LV_MAX (3U)
//static U8 su8DutyCfg[CTRL_LV_MAX] =
//{
//    60U,
//    67U,
//    70U,
//    73U,
//    76U,
//    85U,
//    95U,
//    99U,
//};

static U8 su8DutyCfg[CTRL_LV_MAX] =
{
	85U,
    41U,
	5U,
};

static U8 su8ECCtlrLv = 0U;


void PWM_Init(void)
{
    stc_tmra_init_t stcTmraInit;
    stc_tmra_pwm_init_t stcPwmInit;

    /* 1. Enable TimerA peripheral clock. */
    FCG_Fcg2PeriphClockCmd(TMRA_PERIPH_CLK, ENABLE);

    /* 2. Set a default initialization value for stcTmraInit. */
    (void)TMRA_StructInit(&stcTmraInit);

    /* 3. Modifies the initialization values depends on the application. */
    stcTmraInit.sw_count.u8CountMode = TMRA_MD_SAWTOOTH;
    stcTmraInit.sw_count.u8CountDir  = TMRA_DIR_UP;
    stcTmraInit.u32PeriodValue = TMRA_PERIOD_VAL;
    (void)TMRA_Init(TMRA_UNIT, &stcTmraInit);

    /* 4. Set the comparison reference value. */
    (void)TMRA_PWM_StructInit(&stcPwmInit);
    stcPwmInit.u32CompareValue = TMRA_PWM_CMP_VAL;
    stcPwmInit.u16CompareMatchPolarity = TMRA_PWM_LOW;
    stcPwmInit.u16PeriodMatchPolarity  = TMRA_PWM_HIGH;

    GPIO_SetFunc(TMRA_PWM_PORT, TMRA_PWM_PIN, TMRA_PWM_PIN_FUNC);
    (void)TMRA_PWM_Init(TMRA_UNIT, TMRA_PWM_CH, &stcPwmInit);
    TMRA_PWM_OutputCmd(TMRA_UNIT, TMRA_PWM_CH, ENABLE);

    TMRA_Start(TMRA_UNIT);
}


void ECCtrl_Taks(void)
{

    static U32 su32Duty = 20U;

    su32Duty+=10U;

    if(su32Duty > 99)
    {
        su32Duty = 10U;
    }
    TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, su32Duty * TMRA_PERIOD_VAL / 100 );
}

void KEY1_IrqCallback(void)
{
    su8ECCtlrLv ++;

    if(su8ECCtlrLv >= CTRL_LV_MAX)
    {
        su8ECCtlrLv = 0U;
    }

    if(su8ECCtlrLv == 0U)
    {
        TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, TMRA_PERIOD_VAL - 1); //100%
        //TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, 10 * TMRA_PERIOD_VAL / 100);
    }
    else
    {
        TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, su8DutyCfg[su8ECCtlrLv] * TMRA_PERIOD_VAL / 100 );
    }
}

//void KEY4_IrqCallback(void)
//{
//    if(su8ECCtlrLv == 0U)
//    {
//        su8ECCtlrLv = CTRL_LV_MAX - 1U;
//    }
//    else
//    {
//        su8ECCtlrLv --;
//    }
//
//    if(su8ECCtlrLv == CTRL_LV_MAX - 1U)
//    {
//        TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, TMRA_PERIOD_VAL - 1);
//    }
//    else
//    {
//        TMRA_SetCompareValue(TMRA_UNIT, TMRA_PWM_CH, su8DutyCfg[su8ECCtlrLv] * TMRA_PERIOD_VAL / 100 );
//    }
//}


