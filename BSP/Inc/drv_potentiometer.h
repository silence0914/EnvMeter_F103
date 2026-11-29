//
// Created by wangm on 2026/11/28.
//

#ifndef ENVMETER_F103_DEV_POTENTIOMETER_H
#define ENVMETER_F103_DEV_POTENTIOMETER_H
#include "stm32f1xx_hal.h"

typedef struct DRV_Potentiometer {
    ADC_HandleTypeDef* hADCx;
} DRV_Potentiometer;

void DRV_Potentiometer_Init(DRV_Potentiometer* this, ADC_HandleTypeDef* hADCx);
void DRV_Potentiometer_Start(DRV_Potentiometer* this);
uint32_t DRV_Potentiometer_GetValue(DRV_Potentiometer* this);

#endif //ENVMETER_F103_DEV_POTENTIOMETER_H
