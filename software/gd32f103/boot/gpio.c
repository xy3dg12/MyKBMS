/**
  ******************************************************************************
  * File Name          : gpio.c
  * Description        : This file provides code for the configuration
  *                      of all used GPIO pins.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2019 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>

#include "include/wttc_types.h"
#include "gpio.h"
#include "app_error.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as 
        * Analog 
        * Input 
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{
  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
}

/* USER CODE BEGIN 2 */

struct  
{
    GPIO_TypeDef  *GPIOx;
    uint16         Pin;
}c_astPinList[] =
{
    { GPIOB, GPIO_PIN_8 },  // DRV4         0
    { NULL , 0          },  // 
    { GPIOA, GPIO_PIN_9 },  // DRV12
    { GPIOA, GPIO_PIN_8 },  // DRV13

    { NULL , 0          },  // CAPSLED      4
    { GPIOB, GPIO_PIN_0 },  // HOTKEY
    { GPIOA, GPIO_PIN_7 },  // SEN0
    { GPIOA, GPIO_PIN_6 },  // SEN1

    { GPIOA, GPIO_PIN_5 },  // SEN2         8
    { GPIOA, GPIO_PIN_4 },  // SEN3
    { GPIOB, GPIO_PIN_14},  // DRV15
    { GPIOB, GPIO_PIN_15},  // DRV14

    { GPIOA, GPIO_PIN_15},  // DRV10        c
    { GPIOA, GPIO_PIN_3 },  // SEN4
    { GPIOA, GPIO_PIN_2 },  // SEN5
    { GPIOA, GPIO_PIN_1 },  // SEN6

    { GPIOB, GPIO_PIN_3 },  // DRV9         10
    { GPIOB, GPIO_PIN_4 },  // DRV8
    { GPIOB, GPIO_PIN_5 },  // DRV7
    { GPIOB, GPIO_PIN_6 },  // DRV6

    { GPIOB, GPIO_PIN_7 },  // DRV5         14
    { GPIOB, GPIO_PIN_9 },  // DRV3
    { GPIOC, GPIO_PIN_13},  // DRV2
    { GPIOA, GPIO_PIN_0 },  // SEN7

    { NULL , 0          },  // PWSWITCH     18
    { GPIOC, GPIO_PIN_14},  // DRV1
    { GPIOC, GPIO_PIN_15},  // DRV0
    { GPIOA, GPIO_PIN_10},  // DRV11

    { NULL,  0          },  // TP4_RESET    1c
    { GPIOB, GPIO_PIN_13},  // TP4_CLK
    { GPIOB, GPIO_PIN_12},  // TP4_DATA
    { NULL , 0          },  // MUTELED

    { NULL , 0          },  // MICMUTELED   20
    { NULL , 0          },  // PWRLED
    { GPIOB, GPIO_PIN_1 },  // LED_VCC
    { GPIOB, GPIO_PIN_11},  // LED2

    { GPIOB, GPIO_PIN_10},  // LED3         24
    { NULL , 0          },  // BL_VCC
    { NULL , 0          },  // BL_PWM
    { GPIOB, GPIO_PIN_2 },  // LED1

};

void gpio_cfg_input ( uint32_t u32PinNum )
{
    GPIO_InitTypeDef gpio;

    if( u32PinNum >= (sizeof(c_astPinList)/sizeof(c_astPinList[0])) )
    {
        APP_ERROR_HANDLER( 0x7987 );
    }

    if( c_astPinList[u32PinNum].GPIOx == NULL )
    {
        return;
    }

    gpio.Mode      = GPIO_MODE_INPUT;
    gpio.Speed     = GPIO_SPEED_FREQ_MEDIUM;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Pin       = c_astPinList[u32PinNum].Pin;
    HAL_GPIO_Init(   c_astPinList[u32PinNum].GPIOx, &gpio);
}

void gpio_cfg_output( uint32_t u32PinNum )
{
    GPIO_InitTypeDef gpio;

    if( u32PinNum >= (sizeof(c_astPinList)/sizeof(c_astPinList[0])) )
    {
        APP_ERROR_HANDLER( 0x7987 );
    }

    if( c_astPinList[u32PinNum].GPIOx == NULL )
    {
        return;
    }

    gpio.Mode      = GPIO_MODE_OUTPUT_PP;
    gpio.Speed     = GPIO_SPEED_FREQ_MEDIUM;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Pin       = c_astPinList[u32PinNum].Pin;
    HAL_GPIO_Init(   c_astPinList[u32PinNum].GPIOx, &gpio);
}

void gpio_pin_clear ( uint32_t u32PinNum )
{
    if( u32PinNum >= (sizeof(c_astPinList)/sizeof(c_astPinList[0])) )
    {
        APP_ERROR_HANDLER( 0x7987 );
    }

    if( c_astPinList[u32PinNum].GPIOx == NULL )
    {
        return;
    }

    HAL_GPIO_WritePin( c_astPinList[u32PinNum].GPIOx, c_astPinList[u32PinNum].Pin, GPIO_PIN_RESET );
}

void gpio_pin_set   ( uint32_t u32PinNum )
{
    if( u32PinNum >= (sizeof(c_astPinList)/sizeof(c_astPinList[0])) )
    {
        APP_ERROR_HANDLER( 0x7987 );
    }

    if( c_astPinList[u32PinNum].GPIOx == NULL )
    {
        return;
    }

    HAL_GPIO_WritePin( c_astPinList[u32PinNum].GPIOx, c_astPinList[u32PinNum].Pin, GPIO_PIN_SET );
}

int  gpio_pin_read  ( uint32_t u32PinNum )
{
    if( u32PinNum >= (sizeof(c_astPinList)/sizeof(c_astPinList[0])) )
    {
        APP_ERROR_HANDLER( 0x7987 );
    }

    if( c_astPinList[u32PinNum].GPIOx == NULL )
    {
        return 1;
    }

    if( HAL_GPIO_ReadPin( c_astPinList[u32PinNum].GPIOx, c_astPinList[u32PinNum].Pin ) )
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/* USER CODE END 2 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
