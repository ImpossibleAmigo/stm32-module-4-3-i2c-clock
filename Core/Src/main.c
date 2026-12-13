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
#include "i2c.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "ds1307.h"
#include "ds18b20.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
  TEMP_WAITING = 0,
  TEMP_OK,
  TEMP_ERR
} TempStatus_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FORCE_SET_RTC_TIME   0
#define CLOCK_POLL_MS        200U
#define DS18B20_CONV_WAIT_MS 800U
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
static void Clock_Init(void);
static HAL_StatusTypeDef Clock_ReadTime(DS1307_DateTime_t *dt);
static void Clock_UpdateDisplay(const DS1307_DateTime_t *dt, int16_t temp_x10, TempStatus_t temp_status);
static void Clock_ShowError(const char *msg);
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
  MX_I2C1_Init();
  MX_I2C3_Init();
  /* USER CODE BEGIN 2 */
  Clock_Init();

  DS1307_DateTime_t current_time = {0};
  uint8_t last_second = 0xFFU;
  uint32_t last_poll_tick = 0U;

  int16_t temp_x10 = 0;
  TempStatus_t temp_status = TEMP_WAITING;
  bool ds18b20_conv_started = DS18B20_StartConversion();
  uint32_t ds18b20_conv_tick = HAL_GetTick();
  if (!ds18b20_conv_started) {
    temp_status = TEMP_ERR;
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();
    if ((now - last_poll_tick) >= CLOCK_POLL_MS) {
      last_poll_tick = now;

      if (Clock_ReadTime(&current_time) == HAL_OK) {
        if (current_time.seconds != last_second) {
          last_second = current_time.seconds;

          if (!ds18b20_conv_started) {
            ds18b20_conv_started = DS18B20_StartConversion();
            ds18b20_conv_tick = now;
            if (!ds18b20_conv_started) {
              temp_status = TEMP_ERR;
            }
          } else if ((now - ds18b20_conv_tick) >= DS18B20_CONV_WAIT_MS) {
            if (DS18B20_ReadTemperature(&temp_x10)) {
              temp_status = TEMP_OK;
            } else {
              temp_status = TEMP_ERR;
            }
            ds18b20_conv_started = DS18B20_StartConversion();
            ds18b20_conv_tick = now;
          }

          Clock_UpdateDisplay(&current_time, temp_x10, temp_status);
          HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        }
      } else {
        Clock_ShowError("DS1307 I2C ERR");
      }
    }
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 12;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
static void Clock_Init(void) {
  ssd1306_Init();
  DS18B20_Init();

  ssd1306_Fill(Black);
  ssd1306_SetCursor(18, 26);
  ssd1306_WriteString((char *)"Init RTC...", Font_7x10, White);
  ssd1306_UpdateScreen();

  if (DS1307_Init(&hi2c1) != HAL_OK) {
    Clock_ShowError("DS1307 NOT FOUND");
    return;
  }

  /* Виставляємо час, якщо увімкнено FORCE_SET_RTC_TIME або осцилятор DS1307 зупинений (CH=1) */
  if (FORCE_SET_RTC_TIME || !DS1307_IsRunning(&hi2c1)) {
    DS1307_DateTime_t init_dt = {
        .hours       = 23,
        .minutes     = 0,
        .seconds     = 0,
        .day_of_week = 7,    /* 7 = Sun */
        .date        = 13,
        .month       = 12,
        .year        = 2026
    };
    DS1307_SetDateTime(&hi2c1, &init_dt);
  }
}

static HAL_StatusTypeDef Clock_ReadTime(DS1307_DateTime_t *dt) {
  return DS1307_GetDateTime(&hi2c1, dt);
}

static void Clock_UpdateDisplay(const DS1307_DateTime_t *dt, int16_t temp_x10, TempStatus_t temp_status) {
  static const char spinner_chars[4] = {'|', '/', '-', '\\'};
  char date_buf[20];
  char hm_buf[8];
  char sec_buf[6];
  char temp_buf[16];
  char spin_buf[2] = {spinner_chars[dt->seconds % 4U], '\0'};

  snprintf(date_buf, sizeof(date_buf), "%s %02u.%02u.%04u",
           DS1307_GetDayName(dt->day_of_week), dt->date, dt->month, dt->year);
  snprintf(hm_buf, sizeof(hm_buf), "%02u:%02u", dt->hours, dt->minutes);
  snprintf(sec_buf, sizeof(sec_buf), ":%02u", dt->seconds);

  ssd1306_Fill(Black);

  /* 1. Верхній рядок у стилі Casio: дата + розділювальна лінія */
  ssd1306_SetCursor(15, 1);
  ssd1306_WriteString(date_buf, Font_7x10, White);
  ssd1306_Line(0, 12, 127, 12, White);

  /* 2. Основний час: великі жирні HH:MM і менші :SS праворуч */
  ssd1306_SetCursor(4, 16);
  ssd1306_WriteString(hm_buf, Font_16x26, White);
  ssd1306_SetCursor(88, 23);
  ssd1306_WriteString(sec_buf, Font_11x18, White);

  /* 3. Прогрес-бар секунд (0..59 с -> 0..118 пікселів) */
  ssd1306_DrawRectangle(4, 45, 123, 49, White);
  uint8_t fill_w = (uint8_t)(((uint16_t)dt->seconds * 118U) / 59U);
  if (fill_w > 0U) {
    ssd1306_Line(5, 46, (uint8_t)(4U + fill_w), 46, White);
    ssd1306_Line(5, 47, (uint8_t)(4U + fill_w), 47, White);
    ssd1306_Line(5, 48, (uint8_t)(4U + fill_w), 48, White);
  }

  /* 4. Нижній рядок: температура з DS18B20 + спінер */
  if (temp_status == TEMP_OK) {
    const char *sign = (temp_x10 < 0) ? "-" : "";
    int16_t abs_t = (temp_x10 < 0) ? (int16_t)(-temp_x10) : temp_x10;
    snprintf(temp_buf, sizeof(temp_buf), "T: %s%d.%d", sign, abs_t / 10, abs_t % 10);

    ssd1306_SetCursor(4, 53);
    ssd1306_WriteString(temp_buf, Font_7x10, White);

    /* Знак градуса малюємо колом, бо в ASCII-шрифті його немає */
    uint8_t deg_x = (uint8_t)(4U + (strlen(temp_buf) * 7U) + 2U);
    ssd1306_DrawCircle(deg_x, 55, 1, White);
    ssd1306_SetCursor((uint8_t)(deg_x + 3U), 53);
    ssd1306_WriteString((char *)"C", Font_7x10, White);
  } else if (temp_status == TEMP_WAITING) {
    ssd1306_SetCursor(4, 53);
    ssd1306_WriteString((char *)"T: --.-", Font_7x10, White);
  } else {
    ssd1306_SetCursor(4, 53);
    ssd1306_WriteString((char *)"T: ERR", Font_7x10, White);
  }

  ssd1306_SetCursor(116, 53);
  ssd1306_WriteString(spin_buf, Font_7x10, White);

  ssd1306_UpdateScreen();
}

static void Clock_ShowError(const char *msg) {
  ssd1306_Fill(Black);
  ssd1306_SetCursor(6, 26);
  ssd1306_WriteString((char *)msg, Font_7x10, White);
  ssd1306_UpdateScreen();
}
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
  while (1)
  {
  }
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
