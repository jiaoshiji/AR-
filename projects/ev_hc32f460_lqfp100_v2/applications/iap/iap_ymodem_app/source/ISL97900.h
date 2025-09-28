/*
 * ISL97900.h
 *
 *  Created on: 2024年3月14日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_ISL97900_H_
#define PROJECTS_SOURCE_ISL97900_H_



typedef struct
{
    U8 RedLEDLSB;
    U8 GreenLEDLSB;
    U8 BlueLEDLSB;
    U8 RGBLEDMSB;
}ISL_Current;

typedef struct
{
    U8 Addr;
    U8 Data;
}ISL_TypeDef;




extern void ISL97900_Init(void);
extern void ISL97900_Task(void);
extern void KEY3_IrqCallback(void);
extern void KEY2_IrqCallback(void);
extern U8 GetBlkPercent(void);


#endif /* PROJECTS_SOURCE_ISL97900_H_ */
