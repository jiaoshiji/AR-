/*
 * eeprom.h
 *
 *  Created on: 2024年3月22日
 *      Author: chaoz13
 */

#ifndef PROJECTS_SOURCE_EEPROM_H_
#define PROJECTS_SOURCE_EEPROM_H_




extern void eeprom_init(void);
extern S32 eeprom_writeCalData(uint8_t *pu8Buf, uint32_t u32Len);
extern S32 eeprom_writeCalData2(uint8_t *pu8Buf, uint32_t u32Len);
extern S32 eeprom_readCalData(uint8_t *pu8Buf, uint32_t u32Len);
extern S32 FLASH_WriteData(uint32_t u32Addr, uint8_t *pu8Buff, uint32_t u32Len);

#endif /* PROJECTS_SOURCE_EEPROM_H_ */
