
#include "hc32_ll_def.h"
#include "userdefine.h"
#include "sys_timer.h"
#include "hc32_ll_utility.h"


#define GPT_2msCnt		2U
#define GPT_5msCnt		5U
#define GPT_10msCnt		10U
#define GPT_33msCnt		33U
#define GPT_50msCnt		50U
#define GPT_4msCnt	    4U
#define GPT_1000msCnt	1000U

volatile uint8_t Gpt_1msFlag;
volatile uint8_t Gpt_2msFlag;
volatile uint8_t Gpt_5msFlag;
volatile uint8_t Gpt_10msFlag;
volatile uint8_t Gpt_33msFlag;
volatile uint8_t Gpt_50msFlag;
volatile uint8_t Gpt_100msFlag;
volatile uint8_t Gpt_4msFlag;
volatile uint8_t Gpt_1000msFlag;




static uint32_t Gpt_1msTick = 0;
static uint32_t Gpt_2msTick = 0;
static uint32_t Gpt_5msTick = 0;
static uint32_t Gpt_10msTick = 0;
static uint32_t Gpt_33msTick = 0;
static uint32_t Gpt_50msTick = 0;
static uint32_t Gpt_100msTick = 0;
static uint32_t Gpt_4msTick = 0;
static uint32_t Gpt_1000msTick = 0;


/* Gpt_1ms notification */
void GptConfiguration_1ms(void)
{
    /* 1ms Interrupt*/

    /* 1ms Counter*/
    Gpt_1msTick++;
    Gpt_1msFlag = TRUE;

    /* 2ms Counter*/
    Gpt_2msTick++;
    if (Gpt_2msTick >= GPT_2msCnt)
    {
        Gpt_2msTick = 0;
        Gpt_2msFlag = TRUE;
    }

    /* 4ms Counter*/
    Gpt_4msTick++;
    if (Gpt_4msTick >= GPT_4msCnt)
    {
        Gpt_4msTick = 0;
        Gpt_4msFlag = TRUE;
    }

//    /* 5ms Counter*/
//    Gpt_5msTick++;
//    if (Gpt_5msTick >= GPT_5msCnt)
//    {
//        Gpt_5msTick = 0;
//        Gpt_5msFlag = TRUE;
//    }
//
//    /* 10ms Counter*/
//    Gpt_10msTick++;
//    if (Gpt_10msTick >= GPT_10msCnt)
//    {
//        Gpt_10msTick = 0;
//        Gpt_10msFlag = TRUE;
//    }
//
//    /* 30ms Counter*/
//    Gpt_33msTick++;
//    if (Gpt_33msTick >= GPT_33msCnt)
//    {
//        Gpt_33msTick = 0;
//        Gpt_33msFlag = TRUE;
//    }
//
//    /* 50ms Counter*/
    Gpt_50msTick++;
    if (Gpt_50msTick >= GPT_50msCnt)
    {
        Gpt_50msTick = 0;
        Gpt_50msFlag = TRUE;
    }


   /* 100ms Counter*/
   Gpt_100msTick++;
   if (Gpt_100msTick >= 100)
   {
   	   Gpt_100msTick = 0;
       Gpt_100msFlag = TRUE;
   }

    /* 1000ms Counter*/
    Gpt_1000msTick++;
    if (Gpt_1000msTick >= GPT_1000msCnt)
    {
        Gpt_1000msTick = 0;
        Gpt_1000msFlag = TRUE;
    }
}

// 获取系统时间ms数
uint32_t SysTimer_GetCurMs(void)
{
    return Gpt_1msTick;
}

// 延时一定的ms，最多延时500ms，中间可触发中断
void SysTimer_DelayMs(uint16_t delayMs)
{
    uint32_t u32StartTick = 0U;

    if (delayMs >= 500U)
    {
        delayMs = 500U;
    }

    u32StartTick = SysTimer_GetCurMs();

    while (u32StartTick + delayMs > SysTimer_GetCurMs())
    {
        __NOP();
    }
}

#define Us_Nums 60 / 10   //当前频率145KHz左右

// 延时一定的us，最多延时1000us，中间不可中断,只为了模拟IIC使用，并不少真正的us
void SysTimer_DelayUs(uint16_t delayUs)
{
    uint32_t loop = 0u;

    __disable_irq();

    for (loop = 0; loop < delayUs * Us_Nums; loop++)
    {
        __NOP();
    }

    __enable_irq();
}

void SysTime_Tick(void *userData)
{
    (void)userData;
    GptConfiguration_1ms();
}
