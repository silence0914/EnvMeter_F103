//
// Created by wangm on 2026/11/29.
//

#ifndef ENVMETER_F103_SINGLE_INSTANCE_H
#define ENVMETER_F103_SINGLE_INSTANCE_H

typedef struct DRV_Oled DRV_Oled;
typedef struct BSP_Led BSP_Led;
typedef struct APP_Sensor APP_Sensor;
typedef struct BSP_Usart BSP_Usart;

DRV_Oled* DRV_Oled_GetInstance();
BSP_Led* BSP_Led_GetInstance();
APP_Sensor* APP_Sensor_GetInstance();
BSP_Usart* BSP_Usart_GetInstance();

#endif //ENVMETER_F103_SINGLE_INSTANCE_H
