/*
 * ICM_42688.c
 *
 *  Created on: 2024年3月5日
 *      Author: chaoz13
 */

#include "hc32_ll_def.h"
#include "userdefine.h"
#include "IIC_adapt.h"
#include "hc32_ll_utility.h"
#include "ICM_42688.h"
#include "vcp_uart.h"
#include "hc32_ll_gpio.h"


static void ICM_WriteReg(U8 RegAddr, U8 data)
{
    static uint8_t tx_buf[2];

    tx_buf[0] = RegAddr;
    tx_buf[1] = data;

    IIC_Master_Send(eIIC_IMU, ICM42688_ADDR, tx_buf, 2); // 发送寄存器地址与数据
}

static U8 ICM_ReadReg(U8 RegAddr)
{
    static uint8_t rx_buf[1] = {0};
    static uint8_t tx_buf[1];

    rx_buf[0] = 0; //每次都初始化为0
    tx_buf[0] = RegAddr;

    IIC_Master_Send(eIIC_IMU, ICM42688_ADDR, tx_buf, 1); //发送寄存器地址

    IIC_Master_Receive(eIIC_IMU, ICM42688_ADDR, rx_buf, 1); //读取寄存器数据

    return rx_buf[0];
}

static void ICM_ReadReg_Datas(uint8_t addr, uint8_t size, uint8_t *buf)
{
    static uint8_t tx_buf[1];

    tx_buf[0] = addr;

    IIC_Master_Send(eIIC_IMU, ICM42688_ADDR, tx_buf, 1); //发送寄存器地址

    IIC_Master_Receive(eIIC_IMU, ICM42688_ADDR, buf, size); //读取寄存器数据
}

U16 ICM_Get_TEMP_DATA(void)
{
    U16 tmp = 0U;

    tmp = ICM_ReadReg(TEMP_DATA1) << 8;
    tmp |= ICM_ReadReg(TEMP_DATA0);

    return tmp;
}

U16 ICM_Get_ACCEL_DATA_X(void)
{
    U16 tmp = 0U;

    tmp = ICM_ReadReg(ACCEL_DATA_X1) << 8;
    tmp |= ICM_ReadReg(ACCEL_DATA_X0);

    return tmp;
}

U16 ICM_Get_GYRO_DATA_X(void)
{
    U16 tmp = 0U;

    tmp = ICM_ReadReg(GYRO_DATA_X1) << 8;
    tmp |= ICM_ReadReg(GYRO_DATA_X0);

    return tmp;
}

U16 ICM_Get_TMST_FSYNC(void)
{
    U16 tmp = 0U;

    tmp = ICM_ReadReg(TMST_FSYNCH) << 8;
    tmp |= ICM_ReadReg(TMST_FSYNCL);

    return tmp;
}

float ICM_Get_GYRO_X(void)
{
    float tmp = 0;
    float resolu = 4000.0 / 65536.0;  //陀螺仪分辨率

    tmp = resolu * (float)ICM_Get_GYRO_DATA_X();

    return tmp;
}


//ICM芯片初始化
void ICM_INIT(void)
{
    uint8_t regTmp = 0U;

    //ICM_WriteReg(REG_BANK_SEL , 0x00); //selection bank0
    ICM_WriteReg(DEVICE_CONFIG, 0x01); //Software reset configuration

    SysTick_Delay(2U);

    regTmp = ICM_ReadReg(WHO_AM_I);  //0x47
    //regTmp = ICM_ReadReg(DEVICE_CONFIG);

    //ICM_WriteReg(DRIVE_CONFIG, 0x05); //Control the communication speed(I guess)

    //ICM_WriteReg(INT_CONFIG, 0x02); //interrupt settings

    ICM_WriteReg(PWR_MGMT0, 0x0F); //GYRO LN mode， ACCEL LN mode

    SysTick_Delay(2U);

//    ICM_WriteReg(INT_CONFIG1, 0x00); //this register is to set the interrupt port's Interrupt pulse duration (more details on datasheet)
//
//    ICM_WriteReg(INT_SOURCE0, 0x08); //setting interrupt port's interrupt source

    //陀螺仪配置
    ICM_WriteReg(GYRO_CONFIG0, 0x06);//量程 ±1000dps,采样率为200Hz
    ICM_WriteReg(GYRO_CONFIG1, 0x16);//2nd Order GYRO UI filter， 3rd Order GYRO DEC2_M2 Filter，默认配置
    ICM_WriteReg(GYRO_ACCEL_CONFIG0, 0x10);//Accel LPF：BW=max(400Hz, ODR)/4 (default) ，Gyro LPF：BW=max(400Hz, ODR)/4 (default)

    //加速度计配置
    ICM_WriteReg(ACCEL_CONFIG0,0x67);//量程 ±2g，采样率为200Hz
    ICM_WriteReg(ACCEL_CONFIG1,0x0D);//默认配置

    //ICM_WriteReg(SELF_TEST_CONFIG, 0x1F); //自检
}

void ICM_Task(void)
{
    static U16 su16TestGyro = 0U;
    static U16 su16TestAcc = 0U;
    static U16 su16TestTmp = 0U;
    static U16 su16TestSnc = 0U;
    static U32 start = 0U;
    static U32 end = 0U;
    U8 RxBuf[16] = {0};
    float temp = 0; //摄氏度
    static U32 su32cnt = 0U;
    U8 u8Tmp = 0U;
    U32 u32Tick = 0U;

    su32cnt++;
    u32Tick = SysTick_GetTick();
#if 0
    //su16TestGyro = ICM_ReadReg(WHO_AM_I);  //0x47
    su16TestGyro = ICM_Get_GYRO_DATA_X();
//    su16TestAcc = ICM_Get_ACCEL_DATA_X();
//    su16TestTmp = ICM_Get_TEMP_DATA();
//    su16TestSnc = ICM_Get_TMST_FSYNC();

#else
    //u8Tmp = ICM_ReadReg(WHO_AM_I);  //0x47
    ICM_ReadReg_Datas(TEMP_DATA1, 16, RxBuf);
    su16TestGyro = (RxBuf[12] << 8)| RxBuf[13];
    su16TestAcc = (RxBuf[10] << 8)| RxBuf[11];
    su16TestTmp = (RxBuf[8] << 8)| RxBuf[9];
    su16TestSnc = (RxBuf[14] << 8)| RxBuf[15];
#endif

    extern uint32_t g_su32ErrCnt;
    extern uint32_t g_su32ErrCnt2;
    if((su16TestAcc == 0) && (su16TestGyro == 0U) && (su16TestTmp == 0U))
    {
        g_su32ErrCnt2++;
    }
	//end = SysTick_GetTick() - start;
    sIMUData.stIMU.temp = (S16)((RxBuf[0] << 8) | RxBuf[1]) / 132.48 + 25;
    sIMUData.stIMU.accX = (S16)((RxBuf[2] << 8) | RxBuf[3]) * ACC_Rate;
    sIMUData.stIMU.accY = (S16)((RxBuf[4] << 8) | RxBuf[5]) * ACC_Rate;
    sIMUData.stIMU.accZ = (S16)((RxBuf[6] << 8) | RxBuf[7]) * ACC_Rate;
    sIMUData.stIMU.gyroX = (S16)((RxBuf[8] << 8) | RxBuf[9]) * GYRO_Rate;
    sIMUData.stIMU.gyroY = (S16)((RxBuf[10] << 8) | RxBuf[11]) * GYRO_Rate;
    sIMUData.stIMU.gyroZ = (S16)((RxBuf[12] << 8) | RxBuf[13]) * GYRO_Rate;
    //sIMUData.stIMU.tick = (S16)((RxBuf[14] << 8) | RxBuf[15]) * 1.0;


    //todo zc
    extern U8 Getsu8BlkLv(void);
    //sIMUData.stIMU.tick = Getsu8BlkLv();
    sIMUData.u8IMUData[12] = u32Tick >> 24;
    sIMUData.u8IMUData[13] = u32Tick >> 16;
    sIMUData.u8IMUData[14] = u32Tick >> 8;
    sIMUData.u8IMUData[15] = u32Tick;

//    if((u32Tick / 1000) % 2 == 0U)
//    {
//        GPIO_SetPins(GPIO_PORT_A, GPIO_PIN_07);
//    }
//    else
//    {
//        GPIO_ResetPins(GPIO_PORT_A, GPIO_PIN_07);
//    }
}


























