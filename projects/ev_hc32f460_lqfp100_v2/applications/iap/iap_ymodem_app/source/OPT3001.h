/*
 * OPT3001.h
 *
 *  Created on: 2024年3月13日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_OPT3001_H_
#define PROJECTS_SOURCE_OPT3001_H_


void OPT3001_Init(void);
void OPT3001_Task(void);

//获取环境光滤波平均值
extern float OPT3001_ReadLux(void);

//获取当前环境光等级
extern U8 OPT3001_GetCurLuxLv(void);

extern U8 OPT3001_GetCurAutoBlkPersent(void);


#endif /* PROJECTS_SOURCE_OPT3001_H_ */
