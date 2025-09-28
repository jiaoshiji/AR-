

#include "hc32_ll_def.h"
#include "drc_IIC.h"
#include "sys_timer.h"
#include "hc32_ll_gpio.h"
#include "hc32_ll_utility.h"




#define ACK 0
#define NoACK 1

//控制背光这一路IIC，由于飞线反了，这里SDA与SCL也是反转的
#if 0 //使能后适配装机版本
#define IIC_SCL_1()                 \
    {                               \
        SET_REG_BIT(POSR_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }
#define IIC_SCL_0()               \
    {                             \
        SET_REG_BIT(PORR_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }

#define IIC_SDA_1()                \
    {                              \
        SET_REG_BIT(POSR_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }
#define IIC_SDA_0()                \
    {                              \
        SET_REG_BIT(PORR_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }

#define IIC_SDA_READ() ((READ_REG(PIDR_REG(GPIO_PORT_A)) & (GPIO_PIN_02)) != 0U)

#define IIC_SDA_IN()                \
    {                               \
        CLR_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }
#define IIC_SDA_OUT()                \
    {                                \
        SET_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }

#define IIC_SCL_READ() ((READ_REG(PIDR_REG(GPIO_PORT_A)) & (GPIO_PIN_01)) != 0U)
#define IIC_SCL_IN()                \
    {                               \
        CLR_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }
#define IIC_SCL_OUT()                \
    {                                \
        SET_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }

#else
#define IIC_SCL_1()                 \
    {                               \
        SET_REG_BIT(POSR_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }
#define IIC_SCL_0()               \
    {                             \
        SET_REG_BIT(PORR_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }

#define IIC_SDA_1()                \
    {                              \
        SET_REG_BIT(POSR_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }
#define IIC_SDA_0()                \
    {                              \
        SET_REG_BIT(PORR_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }

#define IIC_SDA_READ() ((READ_REG(PIDR_REG(GPIO_PORT_A)) & (GPIO_PIN_01)) != 0U)

#define IIC_SDA_IN()                \
    {                               \
        CLR_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }
#define IIC_SDA_OUT()                \
    {                                \
        SET_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_01); \
    }

#define IIC_SCL_READ() ((READ_REG(PIDR_REG(GPIO_PORT_A)) & (GPIO_PIN_02)) != 0U)
#define IIC_SCL_IN()                \
    {                               \
        CLR_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }
#define IIC_SCL_OUT()                \
    {                                \
        SET_REG_BIT(POER_REG(GPIO_PORT_A), GPIO_PIN_02); \
    }

#endif

void iic1_gpio_init(void)
{
    IIC_SCL_OUT();
    IIC_SDA_OUT();

    IIC_SCL_1();
    IIC_SDA_1();
//    IIC_SCL_0();
//    IIC_SDA_0();
}

static void soc_iic_start(void)
{
    // IIC 开始信号在SCL高电平的时候SDA下降沿
    IIC_SDA_OUT();
    IIC_SDA_1();
    IIC_SCL_1();
    SysTimer_DelayUs(2);
    IIC_SDA_0();
    SysTimer_DelayUs(2);
    IIC_SCL_0();
    SysTimer_DelayUs(2);
}

static void soc_iic_stop(void)
{
    // IIC 结束信号在SCL高电平的时候SDA上升沿
    IIC_SDA_OUT();
    IIC_SCL_0();
    IIC_SDA_0();
    SysTimer_DelayUs(2);
    IIC_SCL_1();
    SysTimer_DelayUs(2);
    IIC_SDA_1();
    SysTimer_DelayUs(2);
}

static void soc_iic_ack(void)
{
    IIC_SDA_OUT();
    IIC_SDA_0(); /* CPU驱动SDA = 0 */
    SysTimer_DelayUs(2);
    IIC_SCL_1(); /* CPU产生1个时钟 */
    SysTimer_DelayUs(2);
    IIC_SCL_0();
    SysTimer_DelayUs(2);
    IIC_SDA_1(); /* CPU释放SDA总线 */
}

static void soc_iic_no_ack(void)
{
    IIC_SDA_1(); /* CPU驱动SDA = 1 */
    //SysTimer_DelayUs(2);
    IIC_SCL_1(); /* CPU产生1个时钟 */
    SysTimer_DelayUs(2);
    IIC_SCL_0();
    SysTimer_DelayUs(2);
}

static unsigned char soc_iic_wait_ack(void)
{
    unsigned char re;

    IIC_SDA_1(); /* CPU释放SDA总线 */
    IIC_SDA_IN();
    SysTimer_DelayUs(2);
    IIC_SCL_1(); /* CPU驱动SCL = 1, 此时器件会返回ACK应答 */
    SysTimer_DelayUs(2);
    if (IIC_SDA_READ())
    { /* CPU读取SDA口线状态 */
        re = 1;
    }
    else
    {
        re = 0;
    }

    IIC_SCL_0();
    SysTimer_DelayUs(2);
    return re;
}

static unsigned char soc_iic_wait_ack_clock_stretch(void)
{
    unsigned char re;
    uint32_t temp = 0;

    IIC_SDA_1(); /* CPU释放SDA总线 */
    IIC_SDA_IN();
    
    IIC_SCL_1(); /* CPU驱动SCL = 1, 此时器件会返回ACK应答 */
    SysTimer_DelayUs(1);

    /*****************clock stretch add***********/
    IIC_SCL_IN();
    temp = SysTimer_GetCurMs();

    //等待从机释放ACk,最多等3ms，防止死循环不能跳出
    while ((0 == IIC_SCL_READ()) && (SysTimer_GetCurMs() - temp < 3U))
    {
        NOP();
    }
    SysTimer_DelayUs(2);
    /*****************clock stretch add***********/

    if (IIC_SDA_READ())
    { /* CPU读取SDA口线状态 */
        re = 1;
    }
    else
    {
        re = 0;
    }
    IIC_SCL_OUT();

    IIC_SCL_0();
    SysTimer_DelayUs(4);
    return re;
}

static void soc_iic_send_byte(unsigned char _ucByte)
{
    unsigned char i;
    /* 先发送字节的高位bit7 */
    IIC_SDA_OUT();
    for (i = 0; i < 8; i++)
    {
        if (_ucByte & 0x80)
        {
            IIC_SDA_1();
        }
        else
        {
            IIC_SDA_0();
        }
        SysTimer_DelayUs(2);
        IIC_SCL_1();
        SysTimer_DelayUs(2);
        IIC_SCL_0();
        _ucByte <<= 1; /* 左移一个bit */
        //SysTimer_DelayUs(2);
    }
    IIC_SDA_1(); // 释放总线
}


static unsigned char soc_iic_read_byte(void)
{
    unsigned char i;
    unsigned char value;

    /* 读到第1个bit为数据的bit7 */
    value = 0;
    IIC_SDA_IN();
    for (i = 0; i < 8; i++)
    {
        value <<= 1;
        IIC_SCL_1();
        SysTimer_DelayUs(2);
        if (IIC_SDA_READ())
        {
            value++;
        }
        IIC_SCL_0();
        SysTimer_DelayUs(2);
    }
    
    return value;
}

extern uint32_t g_su32JBDRightErrCnt;
void IIC1_Master_Send(uint8_t adr, uint8_t *const tx_buf, uint16_t tx_num)
{
    uint16_t i = 0;
    soc_iic_start();

    adr &= 0xFEU;

    soc_iic_send_byte(adr);

    //右JBD
    if (ACK != soc_iic_wait_ack())
    {
        soc_iic_stop();
        g_su32JBDRightErrCnt ++;
        return;
    }

    // SysTimer_DelayUs(4);
    // SCL_HIGH;

    for (i = 0; i < tx_num; i++)
    {
        soc_iic_send_byte(tx_buf[i]);

        if (ACK != soc_iic_wait_ack())
        {
            soc_iic_stop();
            g_su32JBDRightErrCnt ++;
            return;
        }
    }

    //如果是读指令的写寄存器，不发送Stop位
    if(tx_num > 1)
    {
        soc_iic_stop();
    }
}

void IIC1_Master_Receive(uint8_t adr, uint8_t *const rx_buf, uint16_t rx_num)
{
    uint8_t i = 0U;

    soc_iic_start();

    adr |= 0x01U;
    soc_iic_send_byte(adr);

    //右JBD
    if (ACK != soc_iic_wait_ack())
    {
        soc_iic_stop();
        g_su32JBDRightErrCnt ++;
        return;
    }

    // SysTimer_DelayUs(4);
    // SCL_HIGH;

    if(rx_num > 1U)
    {
        for(i = 0U; i < rx_num - 1U; i++)
        {
            rx_buf[i] = soc_iic_read_byte();
            soc_iic_ack();
        }
    }
    rx_buf[i] = soc_iic_read_byte();

    soc_iic_no_ack();

    //IIC_SCL_1();
    // SysTimer_DelayUs(4);
    // SCL_HIGH;

    soc_iic_stop();
}



