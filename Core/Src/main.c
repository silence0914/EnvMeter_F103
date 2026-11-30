/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "app_sensor.h"
#include "drv_led.h"
#include "drv_oled.h"
#include "single_instance.h"
#include "bsp_usart.h"
#include "drv_buzzer.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

    // DRV_Potentiometer potentiometer;
    // DRV_Potentiometer_Init(&potentiometer, &hadc1);

    APP_Sensor* sensor = APP_Sensor_GetInstance();
    DRV_Led* led = DRV_Led_GetInstance();
    DRV_Oled* oled = DRV_Oled_GetInstance();
    BSP_Usart* usart = BSP_Usart_GetInstance();
    DRV_Buzzer* buzzer = DRV_Buzzer_GetInstance();

    APP_Sensor_Update(sensor);

    uint8_t data[] = {1, 2, 3, 4};
    BSP_Usart_SendData(usart, data, sizeof(data));

    bool active = false;
    uint32_t draw_timer = 0;
    const uint32_t draw_period = 500;
    uint32_t blink_timer = 0;
    const uint32_t blink_period = 1000;
    uint32_t data_upload_timer = 0;
    const uint32_t data_upload_period = 1000;
    while (1) {
        // 获取时间
        uint32_t tick = HAL_GetTick();

        // led闪烁;
        if ((int32_t) (tick - blink_timer) >= 0) {
            blink_timer = tick + blink_period;
            if (active) { DRV_Led_On(led); } else { DRV_Led_Off(led); }
            active = !active;
        }

        // 读取传感器数据并更新oled;

        if ((int32_t) (tick - draw_timer) >= 0) {
            draw_timer = tick + draw_period;
            uint32_t mv = APP_Sensor_GetPotentiometer(sensor);
            int32_t t = APP_Sensor_GetTemperature(sensor);
            uint32_t l = APP_Sensor_GetIllumination(sensor);

            char str[12] = {0};
            APP_Sensor_TempToStr(t, str, 12);

            DRV_Oled_Printf(oled, 0, "POT  %lu.%02lu V",
                            (unsigned long) (mv / 1000u),
                            (unsigned long) ((mv % 1000u) / 10u));

            DRV_Oled_Printf(oled, 1, "LUX  %lu %%", (unsigned long) l);
            DRV_Oled_Printf(oled, 2, "TEMP %s ", str);
            HAL_StatusTypeDef st = DRV_Oled_DrawFrame(oled);
            if (st != HAL_OK) {
                if (st == HAL_BUSY) {
                    BSP_Usart_SendDataStr(usart, "HAL_BUSY\r\n");
                } else if (st == HAL_ERROR) {
                    BSP_Usart_SendDataStr(usart, "HAL_ERROR\r\n");
                } else if (st == HAL_TIMEOUT) {
                    BSP_Usart_SendDataStr(usart, "HAL_TIMEOUT\r\n");
                }
                HAL_I2C_DeInit(oled->hI2c);
                MX_I2C1_Init();
                DRV_Oled_DrawFrame(oled);
            }


            // 温度过高触发蜂鸣器
            if (t > 200) { DRV_Buzzer_On(buzzer); } else { DRV_Buzzer_Off(buzzer); }
        }

        // usart 发送数据到pc;
        if ((int32_t) (tick - data_upload_timer) >= 0) {
            data_upload_timer = tick + data_upload_period;
            uint32_t mv = APP_Sensor_GetPotentiometer(sensor);
            int32_t t = APP_Sensor_GetTemperature(sensor);
            uint32_t l = APP_Sensor_GetIllumination(sensor);

            char data[16];
            char pot[] = "POT:";
            int size = snprintf(data, 16, "%d", (int) mv);
            BSP_Usart_SendDataAndPrefix(usart, (uint8_t*) pot, sizeof(pot) - 1, (uint8_t*) data, size);

            char temp[] = "TEMP:";
            size = snprintf(data, 16, "%ld", (long) t);
            BSP_Usart_SendDataAndPrefix(usart, (uint8_t*) temp, sizeof(temp) - 1, (uint8_t*) data, size);


            char lux[] = "LUX:";
            size = snprintf(data, 16, "%lu", (unsigned long) l);
            BSP_Usart_SendDataAndPrefix(usart, (uint8_t*) lux, sizeof(lux) - 1, (uint8_t*) data, size);
        }

        APP_Sensor_Update(sensor);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1) {}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line number,
       ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
