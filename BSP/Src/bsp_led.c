//
// Created by wangm on 2026/11/29.
//

#include "../Inc/bsp_led.h"

void BSP_LED_Init(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state,
                  uint32_t GPIO_mode_define, uint32_t GPIO_pull_define) {
    GPIO_InitTypeDef gpio_init_struct = {0};
    gpio_init_struct.Pin = GPIO_pin;
    gpio_init_struct.Mode = GPIO_mode_define;
    gpio_init_struct.Pull = GPIO_NOPULL;
    gpio_init_struct.Speed = GPIO_SPEED_LOW;
    BSP_GpioPin_Init(&this->gpio_pin, GPIOx, &gpio_init_struct);
    this->active_state = active_state;
}

void BSP_LED_InitOD(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_LED_Init(this, GPIOx, GPIO_pin, active_state,GPIO_MODE_OUTPUT_OD,GPIO_NOPULL);
}

void BSP_LED_InitPP(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_LED_Init(this, GPIOx, GPIO_pin, active_state,GPIO_MODE_OUTPUT_PP,GPIO_NOPULL);
}

void BSP_LED_InitF103Onboard(BSP_Led* this) {
    BSP_LED_InitOD(this,GPIOC,GPIO_PIN_13, GPIO_PIN_RESET);
}

void BSP_LED_InitOnly(BSP_Led* this, GPIO_TypeDef* GPIOx, uint16_t GPIO_pin, GPIO_PinState active_state) {
    BSP_GpioPin_InitOnly(&this->gpio_pin, GPIOx, GPIO_pin);
    this->active_state = active_state;
}

void BSP_LED_InitF103OnboardOnly(BSP_Led* this) {
    BSP_LED_InitOnly(this,GPIOC,GPIO_PIN_13, GPIO_PIN_RESET);
}

void BSP_Led_On(BSP_Led* this) {
    BSP_GpioPin_SetPin(&this->gpio_pin, this->active_state);
}

void BSP_Led_Off(BSP_Led* this) {
    BSP_GpioPin_SetPin(&this->gpio_pin, this->active_state == GPIO_PIN_RESET ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
