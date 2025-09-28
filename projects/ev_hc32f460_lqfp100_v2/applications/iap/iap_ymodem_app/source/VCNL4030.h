/*
 * VCNL4030.h
 *
 *  Created on: 2024年3月12日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_VCNL4030_H_
#define PROJECTS_SOURCE_VCNL4030_H_

void VCNL4030_Init(void);
void VCNL4030_Task(void);
void VCNL4030_IRQ_Cbk(void);
extern U8 IsGalssWearing(void);

#endif /* PROJECTS_SOURCE_VCNL4030_H_ */
