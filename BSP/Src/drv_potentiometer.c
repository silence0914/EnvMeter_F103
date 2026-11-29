//
// Created by wangm on 2026/11/28.
//

#include "../Inc/drv_potentiometer.h"

#define TIMEOUT 0x05

void DRV_Potentiometer_Init(DRV_Potentiometer* this, ADC_HandleTypeDef* hADCx) {
    this->hADCx = hADCx;
}

void DRV_Potentiometer_Start(DRV_Potentiometer* this) {
    HAL_ADC_Start(this->hADCx);
}

uint32_t DRV_Potentiometer_GetValue(DRV_Potentiometer* this) {
    if (HAL_ADC_PollForConversion(this->hADCx,TIMEOUT) != HAL_OK) { return 0; }
    return HAL_ADC_GetValue(this->hADCx);
}
