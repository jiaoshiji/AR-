/*
 * crc32.c
 *
 *  Created on: 2024年3月19日
 *      Author: chaoz13
 */

#include "hc32_ll.h"
#include "userdefine.h"
#include "crc32.h"




#define CRC32_INIT_VALUE                (0xFFFFFFFFUL)






void crc32_init(void)
{
    uint16_t u16CrcValue;
    uint32_t u32CrcValue;
    uint32_t u32CrcErrorCount = 0UL;
    en_flag_status_t enCrcMatch;
    stc_crc_init_t stcCrcInit;

    /* Enable CRC module clock. */
    FCG_Fcg0PeriphClockCmd(FCG0_PERIPH_CRC, ENABLE);

    stcCrcInit.u32Protocol = CRC_CRC32;
    stcCrcInit.u32InitValue = CRC32_INIT_VALUE;
    stcCrcInit.u32RefIn = CRC_REFIN_ENABLE;
    stcCrcInit.u32RefOut = CRC_REFOUT_ENABLE;
    stcCrcInit.u32XorOut = CRC_XOROUT_ENABLE;

    (void)CRC_Init(&stcCrcInit);

}



//计算CRC32，使用初始值CRC32_INIT_VALUE
U32 crc32_Calculate(const void *pvData, U32 u32Len)
{
    return CRC_CRC32_Calculate(CRC32_INIT_VALUE, CRC_DATA_WIDTH_8BIT, pvData, u32Len);
}

//继续计算CRC32
U32 crc32_AccumulateData(const void *pvData, U32 u32Len)
{
    return CRC_CRC32_AccumulateData(CRC_DATA_WIDTH_8BIT, pvData, u32Len);
}






