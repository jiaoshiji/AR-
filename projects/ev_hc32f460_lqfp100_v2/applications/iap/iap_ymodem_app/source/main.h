/**
 *******************************************************************************
 * @file  intc/intc_extint_key/source/main.h
 * @brief This file contains the including files of main routine.
 @verbatim
   Change Logs:
   Date             Author          Notes
   2022-03-31       CDT             First version
 @endverbatim
 *******************************************************************************
 * Copyright (C) 2022-2023, Xiaohua Semiconductor Co., Ltd. All rights reserved.
 *
 * This software component is licensed by XHSC under BSD 3-Clause license
 * (the "License"); You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                    opensource.org/licenses/BSD-3-Clause
 *
 *******************************************************************************
 */
#ifndef __MAIN_H__
#define __MAIN_H__

#include "hc32_ll.h"
#include "ev_hc32f460_lqfp100_v2_bsp.h"
#include <string.h>

#define EN_AVEE_PORT           (GPIO_PORT_B)
#define EN_AVEE_PIN         (GPIO_PIN_14)
#define EN_AVDD_PORT      (GPIO_PORT_B)
#define EN_AVDD_PIN       (GPIO_PIN_15)
//#define EN_VDDI_PORT
//#define EN_VDDI_PIN
#define EN_1V8_PORT     (GPIO_PORT_A)
#define EN_1V8_PIN      (GPIO_PIN_08)
#endif /* __MAIN_H__ */

/*******************************************************************************
 * EOF (not truncated)
 ******************************************************************************/
