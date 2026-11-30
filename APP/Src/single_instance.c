//
// Created by wangm on 2026/11/29.
//

#include "../Inc/single_instance.h"

#include "adc.h"
#include "app_sensor.h"
#include "i2c.h"
#include "usart.h"
#include "drv_led.h"
#include "bsp_usart.h"
#include "drv_buzzer.h"
#include "drv_oled.h"


#define OLED_ADDRESS 0x78

DRV_Oled* DRV_Oled_GetInstance() {
    static DRV_Oled oled = {0};
    static bool init = false;
    if (!init) {
        DRV_Oled_Init(&oled, &hi2c1, OLED_ADDRESS);
        init = true;
    }
    return &oled;
}

DRV_Led* DRV_Led_GetInstance() {
    static DRV_Led led = {0};
    static bool init = false;
    if (!init) {
        DRV_Led_InitF103OnboardOnly(&led);
        init = true;
    }
    return &led;
}

APP_Sensor* APP_Sensor_GetInstance() {
    static APP_Sensor sensor = {0};
    static bool init = false;
    if (!init) {
        APP_Sensor_Init(&sensor, &hadc1, 100);
        init = true;
    }
    return &sensor;
}

BSP_Usart* BSP_Usart_GetInstance() {
    static BSP_Usart usart = {0};
    static bool init = false;
    if (!init) {
        BSP_Usart_InitOnly(&usart, &huart1);
        init = true;
    }
    return &usart;
}

DRV_Buzzer* DRV_Buzzer_GetInstance() {
    static DRV_Buzzer buzzer = {0};
    static bool init = false;
    if (!init) {
        DRV_Buzzer_InitOnly(&buzzer, GPIOA,GPIO_PIN_0,GPIO_PIN_RESET);
        init = true;
    }
    return &buzzer;
}
