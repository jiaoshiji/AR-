/*
 * vcp_uart.h
 *
 *  Created on: 2024年3月18日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_USB_VCP_UART_H_
#define PROJECTS_SOURCE_USB_VCP_UART_H_

#include "userdefine.h"

#define EEP_DATA_NUM    (4096U)
#define IMU_DATA_NUM    (32U)
#define RES_DATA_NUM    (4U)
#define VSYNC_DATA_NUM    (4U)
#define KEY_VALUE_DATA_NUM    (4U)
#define TEMP_DATA_NUM    (12U + 16)
#define PERIOD_DATA_NUM    (48U)


#define UART_SYNC_CODE (0xF00F55AA)
#define MK_BE16(le16)                     \
    (U16)((((U16)(le16) << 8) & 0xFF00) | \
          (((U16)(le16) >> 8) & 0x00FF)) // little-endian 16 to big-endian 16
#define MK_BE32(le32)                                                                  \
    (U32)((((U32)((le32) & 0x000000FF) << 24)) | (((U32)((le32) & 0x0000FF00) << 8)) | \
          (((U32)(le32) >> 8) & 0x0000FF00) |                                          \
          (((U32)(le32) >> 24) & 0x000000FF)) // little-endian 32 to big-endian 32
#define MK_LE16(be16) MK_BE16(be16)           // big-endian to little-endian
#define MK_LE32(be32) MK_BE32(be32)           // big-endian to little-endian
#define HIGH_U16(u16) (unsigned char)(u16 >> 8)
#define LOW_U16(u16) (unsigned char)(u16)

#define MK_RESP_MSGID(msgId) (MK_BE16(0x8000 | (msgId)))
typedef struct
{
    U32 sync;   // 0xF00F55AA
    U16 len;    // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U16 invLen; // len反码
    U16 msgID;  // 0x81
    U16 sn;
    U8 data[0];
} tStUartHeader;

#define UART_PKT_LEN(payloadLen) ((payloadLen) + 16 /* header12 + crc4 */)
static inline U32 getUartPktLen(tStUartHeader *header)
{
    U16 _len = MK_LE16(header->len);
    return _len + 8 /*head*/ + 4 /*crc32*/;
}

static inline void setUartDataLen(tStUartHeader *header, int payloadLen)
{
    header->len = MK_BE16(payloadLen + 4 /* msgId & sn */);
    header->invLen = ~header->len;
}

static inline U16 getUartDataLen(tStUartHeader *header)
{
    return MK_LE16(header->len);
}

typedef struct
{
    union
    {
        struct
        {
            U32 sync;       // 0xF00F55AA
            U8 lenH;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
            U8 lenL;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
            U8 lenHReverse; // len反码
            U8 lenLReverse; // len反码
            U8 msgIDH;      // 0x81
            U8 msgIDL;      // 0x01
            U8 snH;
            U8 snL;
        };
        tStUartHeader header;
    };

    U32 Response;

    U32 crc;
} tStUartRes;

typedef union
{
    tStUartRes stRes;
    U8 u8Data[RES_DATA_NUM + 16];
} tUnUartRes;

typedef struct
{
    U32 sync;       // 0xF00F55AA
    U8 lenH;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; // len反码
    U8 lenLReverse; // len反码
    U8 msgIDH;      // 0x00
    U8 msgIDL;      // 0x02
    U8 snH;
    U8 snL;

    U32 syncTick; // ms

    U32 crc;
} tStUartVSync;

typedef union
{
    tStUartVSync stVSync;
    U8 u8Data[VSYNC_DATA_NUM + 16];
} tUnUartVSync;

//添加温度传感器数据结构体定义
typedef struct
{
    U32 sync;       // 0xF00F55AA
    U8 lenH;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; // len反码
    U8 lenLReverse; // len反码
    U8 msgIDH;      // 0x00
    U8 msgIDL;      // 0x03
    U8 snH;
    U8 snL;

    U32 Reg1;
    U32 Reg2;
    U32 Reg3;
    U32 Reg4;

    S16 s16L_R; //左侧R panel温度值
    S16 s16L_G; //左侧G panel温度值
    S16 s16L_B; //左侧B panel温度值
    S16 s16R_R; //右侧R panel温度值
    S16 s16R_G; //右侧G panel温度值
    S16 s16R_B; //右侧B panel温度值

    U32 crc;
} tStTempValue;
typedef union
{
    tStTempValue stTempValue;
    U8 u8Data[TEMP_DATA_NUM + 16];
} tUnTempValue;

typedef struct
{
    U32 sync;       //0xF00F55AA
    U8 lenH;        //消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        //消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; //len反码
    U8 lenLReverse; //len反码
    U8 msgIDH;      //0x00
    U8 msgIDL;      //0x02
    U8 snH;
    U8 snL;

    U32 keyValue;   //按键值

    U32 crc;
}tStKeyValue;

typedef union
{
    tStKeyValue stKeyValue;
    U8 u8Data[KEY_VALUE_DATA_NUM + 16];
}tUnstKeyValue;

typedef struct
{
    U32 sync;       //0xF00F55AA
    U8 lenH;        //消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        //消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; //len反码
    U8 lenLReverse; //len反码
    U8 msgIDH;      //0x81
    U8 msgIDL;      //0x01
    U8 snH;
    U8 snL;

    U8 CalData[EEP_DATA_NUM];

    U32 crc;
} tStUartCal;

typedef union
{
    tStUartCal stCal;
    U8 u8Data[EEP_DATA_NUM + 16U];
} tUnUartCal;

typedef struct
{
    U32 sync;       // 0xF00F55AA
    U8 lenH;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; // len反码
    U8 lenLReverse; // len反码
    U8 msgIDH;      // 0x0
    U8 msgIDL;      // 0x01
    U8 snH;
    U8 snL;

    float tick; // ms
    float accX; // g
    float accY;
    float accZ;
    float gyroX; // deg/s
    float gyroY;
    float gyroZ;
    float temp; // 摄氏度

    U32 crc; // 初始值 = 0xFFFFFFFF,poly=04C11DB7,结果异或值 = 0xFFFFFFFF
} tStUartIMU;

typedef union
{
    tStUartIMU stIMU;
    U8 u8IMUData[IMU_DATA_NUM + 16U];
} tUnUartIMU;

typedef struct
{
    U32 sync;       // 0xF00F55AA
    U8 lenH;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenL;        // 消息长度，从len以后第一个字节开始，到crc截至(不包含crc
    U8 lenHReverse; // len反码
    U8 lenLReverse; // len反码
    U8 msgIDH;      // 0x0
    U8 msgIDL;      // 0x01
    U8 snH;
    U8 snL;

    U8 u8Buf[PERIOD_DATA_NUM];

    U32 crc; // 初始值 = 0xFFFFFFFF,poly=04C11DB7,结果异或值 = 0xFFFFFFFF
} tStUartPeriod;

typedef union
{
    tStUartPeriod stPeriod;
    U8 u8PeriodData[PERIOD_DATA_NUM + 16U];
} tUnUartPeriod;

#define GLASS_DEVICE_IMU 0
#define GLASS_DEVICE_RDC 1
#define GLASS_DEVICE_OPT3001 2
#define GLASS_DEVICE_VCNL4030 3
#define GLASS_DEVICE_ISL97900_1 4
#define GLASS_DEVICE_ISL97900_2 5
#define JBD_L_R	0x10
#define JBD_L_G	0x11
#define JBD_L_B	0x12
#define JBD_R_R	0x20
#define JBD_R_G	0x21
#define JBD_R_B	0x22

typedef struct _DeviceReg
{
    int device;
    int reg;
} DeviceReg;

typedef struct _DeviceRegValue
{
    int device;
    int reg;
    U32 value;
} DeviceRegValue;

extern tUnUartIMU sIMUData;

extern void vpc_uart_init(void);
extern void vcp_uart_task(void);
extern void vcp_send_vsync(void);
extern void vcp_send_KeyValue(void);
extern void vcp_uart_rx(U8 *Buf, U32 Len);
extern void vcp_rx_data_pro(void);
extern void LT7911_VSYNC_Irq(void);
extern void Irq_SetKeyValue(U8 value);
extern void vcp_send_temp(void);
#endif /* PROJECTS_SOURCE_USB_VCP_UART_H_ */
