/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <typedef.h>
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
void Lcd(const char*, uint8_t, uint8_t, bool);
int8_t TakePill(uint8_t);
int8_t LoadBox(uint16_t);
int8_t UnloadBox(uint16_t);
void LedBar_on(uint8_t);
void LedBar_off();
void DimLed(uint8_t, uint8_t, uint16_t);
void Vac(uint8_t);
void Vibr(int8_t);
void Tray(int8_t);
void Unlock();
void Lock();
bool PillTrap(uint16_t);
void ReturnMsg(char*);
void UART_FlushAndStart();

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define UNLOCK_Pin GPIO_PIN_14
#define UNLOCK_GPIO_Port GPIOC
#define VIBR_Pin GPIO_PIN_0
#define VIBR_GPIO_Port GPIOA
#define VIBRN_Pin GPIO_PIN_1
#define VIBRN_GPIO_Port GPIOA
#define SRDATA_Pin GPIO_PIN_5
#define SRDATA_GPIO_Port GPIOA
#define RCLK_Pin GPIO_PIN_6
#define RCLK_GPIO_Port GPIOA
#define SRCLK_Pin GPIO_PIN_7
#define SRCLK_GPIO_Port GPIOA
#define PRSR_IN_Pin GPIO_PIN_0
#define PRSR_IN_GPIO_Port GPIOB
#define STEP1_Pin GPIO_PIN_2
#define STEP1_GPIO_Port GPIOB
#define STEP2_Pin GPIO_PIN_10
#define STEP2_GPIO_Port GPIOB
#define STEP3_Pin GPIO_PIN_11
#define STEP3_GPIO_Port GPIOB
#define STEP4_Pin GPIO_PIN_12
#define STEP4_GPIO_Port GPIOB
#define DIAG1_Pin GPIO_PIN_13
#define DIAG1_GPIO_Port GPIOB
#define DIAG1_EXTI_IRQn EXTI4_15_IRQn
#define DIAG2_Pin GPIO_PIN_14
#define DIAG2_GPIO_Port GPIOB
#define DIAG2_EXTI_IRQn EXTI4_15_IRQn
#define RGB_Pin GPIO_PIN_15
#define RGB_GPIO_Port GPIOB
#define K1_Pin GPIO_PIN_8
#define K1_GPIO_Port GPIOA
#define K1_EXTI_IRQn EXTI4_15_IRQn
#define ROTENCDR_Pin GPIO_PIN_9
#define ROTENCDR_GPIO_Port GPIOA
#define ROTENCDR_EXTI_IRQn EXTI4_15_IRQn
#define ROTN_Pin GPIO_PIN_10
#define ROTN_GPIO_Port GPIOA
#define ROT_Pin GPIO_PIN_11
#define ROT_GPIO_Port GPIOA
#define LED_BAR_Pin GPIO_PIN_4
#define LED_BAR_GPIO_Port GPIOB
#define VACUME_Pin GPIO_PIN_5
#define VACUME_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
