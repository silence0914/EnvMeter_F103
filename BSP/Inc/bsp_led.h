//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_BSP_LED_H
#define ENVMETER_F103_BSP_LED_H
#include "bsp_gpio.h"

typedef struct BSP_Led {
    BSP_GpioPin gpio_pin;
    GPIO_PinState active_state;
} BSP_Led;

void BSP_LED_Init(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state,
                  uint32_t GPIO_mode_define, uint32_t GPIO_pull_define);
void BSP_LED_InitOD(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);
void BSP_LED_InitPP(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);
void BSP_LED_InitF103Onboard(BSP_Led* this);

void BSP_LED_InitOnly(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state);
void BSP_LED_InitF103OnboardOnly(BSP_Led* this);
void BSP_Led_On(BSP_Led* this);
void BSP_Led_Off(BSP_Led* this);

#endif //ENVMETER_F103_BSP_LED_H
