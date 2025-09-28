/*
 * crc32.h
 *
 *  Created on: 2024年3月19日
 *      Author: chaoz13
 */

#ifndef PROJECTS_EV_HC32F460_LQFP100_V2_EXAMPLES_INTC_INTC_EXTINT_KEY_SOURCE_USB_CRC32_H_
#define PROJECTS_EV_HC32F460_LQFP100_V2_EXAMPLES_INTC_INTC_EXTINT_KEY_SOURCE_USB_CRC32_H_


//反转U32 数据高低字节
#define RevU32Byte(v) (((v & 0x000000FF) << 24) | ((v & 0x0000FF00) << 8) | \
                ((v & 0x00FF0000) >> 8) | ((v & 0xFF000000) >> 24))

extern void crc32_init(void);
extern U32 crc32_Calculate(const void *pvData, U32 u32Len);
extern U32 crc32_AccumulateData(const void *pvData, U32 u32Len);

#endif /* PROJECTS_EV_HC32F460_LQFP100_V2_EXAMPLES_INTC_INTC_EXTINT_KEY_SOURCE_USB_CRC32_H_ */
