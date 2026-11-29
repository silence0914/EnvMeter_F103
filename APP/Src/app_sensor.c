//
// Created by wangm on 2026/11/29.
//
// ADC 采样调度：什么时候采、原始码存哪、读的时候取哪一路。
// 具体"ADC 码 → 电压/温度/照度"的换算全部在 app_convert.c 里，本文件不再放表。
//

#include "../Inc/app_sensor.h"
#include "../Inc/app_convert.h"

#include "stm32f1xx_hal.h"

void APP_Sensor_Init(APP_Sensor* this, ADC_HandleTypeDef* hADCx, uint16_t period) {
    this->hADCx = hADCx;
    this->period = period;
    this->next_update = HAL_GetTick() + period;
}

void APP_Sensor_Update(APP_Sensor* this) {
    const uint32_t tick = HAL_GetTick();

    /* 用有符号差值比较，HAL_GetTick() 回绕（约 49.7 天）时也不会误判 */
    if ((int32_t) (tick - this->next_update) < 0) { return; }
    this->next_update = tick + this->period;
    HAL_ADC_Start_DMA(this->hADCx, (uint32_t*) this->channel_value, SENSOR_ADC_COUNT);
}

uint16_t APP_Sensor_GetRaw(APP_Sensor* this, uint8_t index) {
    if (index >= SENSOR_ADC_COUNT) {
        return 0;
    }
    return this->channel_value[index];
}

/* 下面几个都是薄封装：取原始码 → 交给 app_convert 换算。
 * 需要新物理量时，在 app_convert 里加一个 Conv_ 函数，这里再加一行。 */

uint32_t APP_Sensor_GetPotentiometer(APP_Sensor* this) {
    return Conv_AdcToMillivolt(APP_Sensor_GetRaw(this, SENSOR_IDX_POT));
}

int32_t APP_Sensor_GetTemperature(APP_Sensor* this) {
    return Conv_AdcToTemperature10(APP_Sensor_GetRaw(this, SENSOR_IDX_NTC));
}

uint32_t APP_Sensor_GetIllumination(APP_Sensor* this) {
    return Conv_AdcToLightPercent(APP_Sensor_GetRaw(this, SENSOR_IDX_LDR));
}

uint32_t APP_Sensor_GetLuxX10(APP_Sensor* this) {
    return Conv_AdcToLux10(APP_Sensor_GetRaw(this, SENSOR_IDX_LDR));
}

const char* APP_Sensor_TempToStr(int32_t t10, char* buf, uint32_t buf_size) {
    return Conv_Temp10ToStr(t10, buf, buf_size);
}
