/*
 * eeprom.c
 *
 *  Created on: 2024年3月22日
 *      Author: chaoz13
 */

#include "main.h"
#include "userdefine.h"
#include "eeprom.h"

#define EEP_ADDR    (EFM_SECTOR_ADDR(60))
#define EEP2_ADDR    (EFM_SECTOR_ADDR(8) - 8)

void eeprom_init(void)
{
    uint32_t u32Addr0, u32Addr1;
    uint8_t u8TestBuf[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    uint8_t u8ReadBuf1[20] = {0};

    while (SET != EFM_GetStatus(EFM_FLAG_RDY)) {;}

    /* EFM_FWMC write enable */
    EFM_FWMC_Cmd(ENABLE);

    /* Hold bus while erase & program */
    EFM_SetBusStatus(EFM_BUS_HOLD);

    /* Erase sector 60 . */
    u32Addr0 = EEP_ADDR;

    EFM_ReadByte(u32Addr0, u8ReadBuf1, sizeof(u8TestBuf));

    EFM_SetBusStatus(EFM_BUS_RELEASE);

    EFM_FWMC_Cmd(DISABLE);
}

S32 eeprom_writeCalData(uint8_t *pu8Buf, uint32_t u32Len)
{
    S32 s32Ret = 0;

    __disable_irq();

    LL_PERIPH_WE(LL_PERIPH_EFM);

    while (SET != EFM_GetStatus(EFM_FLAG_RDY)) {;}

    /* EFM_FWMC write enable */
    EFM_FWMC_Cmd(ENABLE);

    /* Hold bus while erase & program */
    EFM_SetBusStatus(EFM_BUS_HOLD);

    s32Ret = EFM_SectorErase(EEP_ADDR);

    if(s32Ret == LL_OK)
    {
        /* Sequence program. */
        s32Ret = EFM_SequenceProgram(EEP_ADDR, pu8Buf, u32Len);
    }

    EFM_SetBusStatus(EFM_BUS_RELEASE);

    EFM_FWMC_Cmd(DISABLE);

    LL_PERIPH_WP(LL_PERIPH_EFM);

    __enable_irq();

    return s32Ret;
}

S32 eeprom_readCalData(uint8_t *pu8Buf, uint32_t u32Len)
{
    S32 s32Ret = 0;

    __disable_irq();

    LL_PERIPH_WE(LL_PERIPH_EFM);

    while (SET != EFM_GetStatus(EFM_FLAG_RDY)) {;}

    /* EFM_FWMC write enable */
    EFM_FWMC_Cmd(ENABLE);

    /* Hold bus while erase & program */
    EFM_SetBusStatus(EFM_BUS_HOLD);

    s32Ret = EFM_ReadByte(EEP_ADDR, pu8Buf, u32Len);

    EFM_SetBusStatus(EFM_BUS_RELEASE);

    EFM_FWMC_Cmd(DISABLE);

    LL_PERIPH_WP(LL_PERIPH_EFM);

    __enable_irq();

    return s32Ret;
}

#define FLASH_BASE                      (EFM_START_ADDR)
#define FLASH_SIZE                      (EFM_END_ADDR + 1U)
S32 FLASH_WriteData(uint32_t u32Addr, uint8_t *pu8Buff, uint32_t u32Len)
{
    S32 s32Ret = 0;

    if ((pu8Buff == NULL) || (u32Len == 0U) || ((u32Addr + u32Len) > (FLASH_BASE + FLASH_SIZE))) {
        return LL_ERR_INVD_PARAM;
    }
    if (0UL != (u32Addr % 4U)) {
        return LL_ERR_ADDR_ALIGN;
    }

    __disable_irq();

    LL_PERIPH_WE(LL_PERIPH_EFM);

    while (SET != EFM_GetStatus(EFM_FLAG_RDY)) {;}

    /* EFM_FWMC write enable */
    EFM_FWMC_Cmd(ENABLE);

    /* Hold bus while erase & program */
    EFM_SetBusStatus(EFM_BUS_HOLD);

    s32Ret = EFM_Program(u32Addr, pu8Buff, u32Len);

    EFM_SetBusStatus(EFM_BUS_RELEASE);

    EFM_FWMC_Cmd(DISABLE);

    LL_PERIPH_WP(LL_PERIPH_EFM);

    __enable_irq();

    return s32Ret;
}



S32 eeprom_writeCalData2(uint8_t *pu8Buf, uint32_t u32Len)
{
    S32 s32Ret = 0;

    __disable_irq();

    LL_PERIPH_WE(LL_PERIPH_EFM);

    while (SET != EFM_GetStatus(EFM_FLAG_RDY)) {;}

    /* EFM_FWMC write enable */
    EFM_FWMC_Cmd(ENABLE);

    /* Hold bus while erase & program */
    EFM_SetBusStatus(EFM_BUS_HOLD);

    s32Ret = EFM_SectorErase(EEP2_ADDR);

    if(s32Ret == LL_OK)
    {
        /* Sequence program. */
        s32Ret = EFM_SequenceProgram(EEP2_ADDR, pu8Buf, u32Len);
    }

    EFM_SetBusStatus(EFM_BUS_RELEASE);

    EFM_FWMC_Cmd(DISABLE);

    LL_PERIPH_WP(LL_PERIPH_EFM);

    __enable_irq();

    return s32Ret;
}


