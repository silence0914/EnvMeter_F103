//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_SINGLE_INSTANCE_H
#define ENVMETER_F103_SINGLE_INSTANCE_H

typedef struct DRV_Oled DRV_Oled;
typedef struct DRV_Led DRV_Led;
typedef struct DRV_Buzzer DRV_Buzzer;
typedef struct APP_Sensor APP_Sensor;
typedef struct BSP_Usart BSP_Usart;

DRV_Oled* DRV_Oled_GetInstance();
DRV_Led* DRV_Led_GetInstance();
APP_Sensor* APP_Sensor_GetInstance();
BSP_Usart* BSP_Usart_GetInstance();
DRV_Buzzer* DRV_Buzzer_GetInstance();
#endif //ENVMETER_F103_SINGLE_INSTANCE_H
