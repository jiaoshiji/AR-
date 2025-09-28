#ifndef SYS_TIMER_H
#define SYS_TIMER_H

#define TickInvalidValue	(0xFFFFFFFF)

extern volatile uint8_t Gpt_1msFlag;
extern volatile uint8_t Gpt_2msFlag;
extern volatile uint8_t Gpt_5msFlag;
extern volatile uint8_t Gpt_10msFlag;
extern volatile uint8_t Gpt_33msFlag;
extern volatile uint8_t Gpt_50msFlag;
extern volatile uint8_t Gpt_100msFlag;
extern volatile uint8_t Gpt_4msFlag;
extern volatile uint8_t Gpt_1000msFlag;

extern void Timer_Init(void);

extern void GptConfiguration_1ms(void);
extern uint32_t SysTimer_GetCurMs(void);

// 延时一定的ms，最多延时500ms，中间可触发中断
extern void SysTimer_DelayMs(uint16_t delayMs);

// 延时一定的us，最多延延时1000us，中间不可中断
extern void SysTimer_DelayUs(uint16_t delayUs);

#endif
