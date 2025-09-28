/*
 * IIC_adapt.h
 *
 *  Created on: 2023年6月15日
 *      Author: 14140
 */

#ifndef MIDWARE_IIC_ADAPT_H_
#define MIDWARE_IIC_ADAPT_H_

typedef enum eIIC_Chnl
{
    eIIC_RDC = 0U,  //连接RDC200A
    eIIC_IMU,       //连接IMU ICM-42688
    eIIC_OPT_VCNL,  //连接接近传感器与环境光传感器
    eIIC_ChnlNums
}tIIC_Chnl;


//7bit IIC address
#define ICM42688_ADDR   (0x68)   //ICM传感器，最高400kHz
#define VCNL4030_ADDR  (0x60)  //接近传感器芯片
#define RDC200A_ADDR  (0x4A) //RDC200A
#define OPT3001_ADDR  (0x44) //环境光传感器


#define ISL97900_1_ADDR (0x28) //背光控制芯片1
#define ISL97900_2_ADDR (0x29) //背光控制芯片2

#define JBD13_R_ADDR   (0x59) //JBD芯片
#define JBD13_G_ADDR   (0x5A) //JBD芯片
#define JBD13_B_ADDR   (0x5B) //JBD芯片



extern void IIC_Init(void) ;
extern void IIC_Master_Send(tIIC_Chnl chnl, uint8_t adr, uint8_t *const tx_buf, uint16_t tx_num);
extern void IIC_Master_Receive(tIIC_Chnl chnl, uint8_t adr, uint8_t * const rx_buf, uint16_t rx_num);
//读寄存器的写地址操作，不发送stop位
extern void IIC_Master_SendRead(tIIC_Chnl chnl, uint8_t adr, uint8_t * const tx_buf, uint16_t tx_num);

#endif /* MIDWARE_IIC_ADAPT_H_ */
