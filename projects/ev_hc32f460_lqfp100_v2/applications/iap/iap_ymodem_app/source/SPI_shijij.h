/*
 * SPI_shijij.h
 *
 *  Created on: 2025年9月4日
 *      Author: shijij
 */

#ifndef PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_SPI_SHIJIJ_H_
#define PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_SPI_SHIJIJ_H_

#include "hc32_ll_spi.h"
#include "hc32_ll.h"
#include "ev_hc32f460_lqfp100_v2_bsp.h"
#include <string.h>



void Spi_Config(void);
void SPI_TransCompleteCallback(void);
void SPI_ReceiveCompleteCallback(void);
void JBD13_SPI_WriteData(CM_SPI_TypeDef *SPIx, uint8_t cmd,
        uint32_t addr, const uint8_t *data, uint16_t len);
int32_t JBD13_SPI_ReadData(CM_SPI_TypeDef *SPIx, uint8_t cmd, uint32_t addr,
		uint8_t *rxBuf, uint16_t len);
void shijij_test(void);
void spi_single_transaction(void);
uint16_t w25qxx_read_id(void);
uint32_t w25qxx_read_jedec_id(void);

#endif /* PROJECTS_EV_HC32F460_LQFP100_V2_APPLICATIONS_IAP_IAP_YMODEM_APP_SOURCE_SPI_SHIJIJ_H_ */
