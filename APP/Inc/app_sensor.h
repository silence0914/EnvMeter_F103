//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_APP_SENSOR_H
#define ENVMETER_F103_APP_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

typedef struct __ADC_HandleTypeDef ADC_HandleTypeDef;

#define SENSOR_ADC_COUNT   3
#define SENSOR_FILTER_LEN 8

#define SENSOR_IDX_POT     0    /* Rank1 = ADC_CHANNEL_1 = PA1 电位器 */
#define SENSOR_IDX_NTC     1    /* Rank3 = ADC_CHANNEL_3 = PA3 热敏   */
#define SENSOR_IDX_LDR     2    /* Rank2 = ADC_CHANNEL_2 = PA2 光敏   */

typedef struct APP_Sensor {
    ADC_HandleTypeDef* hADCx;

    /* DMA 目标缓冲区：HALFWORD 对齐，所以必须是 uint16_t。
     * 以前写成 uint32_t[] 时，DMA 会把 CH1|CH2<<16 压进一个元素。 */
    uint16_t channel_value[SENSOR_ADC_COUNT];

    uint32_t period;      /* 采样周期 ms */
    uint32_t next_update; /* 下次允许刷新的 tick */

    // 滤波所需参数;
    uint16_t hist[SENSOR_ADC_COUNT][SENSOR_FILTER_LEN];
    uint32_t hist_sum[SENSOR_ADC_COUNT]; /* 当前窗口内所有值的和 */
    uint8_t hist_pos[SENSOR_ADC_COUNT];  /* 下一个写入位置 */
    uint8_t hist_cnt[SENSOR_ADC_COUNT];  /* 已填入几个（上电初期不足 N） */
} APP_Sensor;

/**
 * app_sensor初始化;
 * @param this 对象实例
 * @param hADCx ADC实例的指针
 * @param period_ms 检测周期  毫秒;
 */
void APP_Sensor_Init(APP_Sensor* this, ADC_HandleTypeDef* hADCx, uint16_t period_ms);

/**
 * 读取参数更新数据;  启动后
 * @param this 实例
 */
void APP_Sensor_Update(APP_Sensor* this);

/* 取某个 rank 的原始 ADC 码（0~4095），index 越界返回 0 */
uint16_t APP_Sensor_GetRaw(APP_Sensor* this, uint8_t index);

/* 电位器：返回毫伏 0~3300 */
uint32_t APP_Sensor_GetPotentiometer(APP_Sensor* this);

/* 温度：返回 0.1°C 定点整数，246 表示 24.6°C，可以为负。
 * 基于 NTC 10k/B3950 查表 + 线性插值，不用 %f。 */
int32_t APP_Sensor_GetTemperature(APP_Sensor* this);

/* 照度：返回 0~100 的“相对照度”百分比（对数刻度，20% ≈ 一个数量级），
 * 不是真实 lux。没有照度计做标定时，这个值用来显示/比较足够。 */
uint32_t APP_Sensor_GetIllumination(APP_Sensor* this);

/* 照度：按 LDR 的 γ 曲线粗略换算的 lux×10，例如 1234 表示 123.4 lux。
 * 精度受 LDR 离散性和 γ 假设限制，只适合“大概量级”。 */
uint32_t APP_Sensor_GetLuxX10(APP_Sensor* this);

/* 把 0.1°C 定点数格式化成 "24.6" / "-3.2"，返回 buf。
 * 避开 nano.specs 不支持 %f 的限制。 */
const char* APP_Sensor_TempToStr(int32_t t10, char* buf, uint32_t buf_size);

#endif //ENVMETER_F103_APP_SENSOR_H
