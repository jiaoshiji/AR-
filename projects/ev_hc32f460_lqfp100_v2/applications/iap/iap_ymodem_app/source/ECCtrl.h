/*
 * ECCtrl.h
 *
 *  Created on: 2024年3月14日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_ECCTRL_H_
#define PROJECTS_SOURCE_ECCTRL_H_



extern void PWM_Init(void);
extern void ECCtrl_Taks(void);
extern void KEY1_IrqCallback(void);
extern void KEY4_IrqCallback(void);

#endif /* PROJECTS_SOURCE_ECCTRL_H_ */
