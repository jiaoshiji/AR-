/*
 * JBD13VGA.h
 *
 *  Created on: 2025年3月26日
 *      Author: chaoz13
 */

#ifndef PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_JBD13VGA_H_
#define PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_JBD13VGA_H_

#define JBD_LEFT    0
#define JBD_RIGHT   1

extern void JBD13_Init(void);
extern void JBD13_Task(void);

extern U32 JBD_ReadReg(U8 LR, U8 addr, U32 RegAddr);

extern S16 JBD13_ReadTemperatureSensor(U8 LR, U8 addr);
void JBD13_jiao_read(void);
void flash_iic();
uint32_t Get_Panle_Temp();
extern void JBD13_WriteRegBuf(U32 RegAddr, U8* data, U32 len);
extern void JBD13_WriteReg_16(U32 RegAddr, U16 data);


#endif /* PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_JBD13VGA_H_ */
