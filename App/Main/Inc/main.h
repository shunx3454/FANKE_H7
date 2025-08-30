/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.h
 * @brief          : Header for main.c file.
 *                   This file contains the common defines of the application.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"
#include <stdio.h>

/* System error output */
#define SYS_ERR(x)                                                                                                     \
    do                                                                                                                 \
    {                                                                                                                  \
        printf("Error:%s\n\t%s:%d\n", x, __FILE__, __LINE__);                                                          \
    } while (0)
#define SYS_LOG(x, y)                                                                                                  \
    do                                                                                                                 \
    {                                                                                                                  \
        printf("%s: %s\n", x, y);                                                                                      \
    } while (0)
#define HAL_CHECK(x)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        if (x != HAL_OK)                                                                                               \
        {                                                                                                              \
            Error_Handler();                                                                                           \
        }                                                                                                              \
    } while (0)

    void Board_Init(void);
    void Error_Handler(void);
    void PeriphClock_Config(void);
    void SystemClock_Config(void);
    void NVIC_Config(void);
    void MPU_Init();
    void Delay_Config(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
