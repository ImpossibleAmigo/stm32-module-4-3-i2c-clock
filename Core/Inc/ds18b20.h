#ifndef __DS18B20_H__
#define __DS18B20_H__

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define DS18B20_PORT    GPIOA
#define DS18B20_PIN     GPIO_PIN_1

void DS18B20_Init(void);
bool DS18B20_StartConversion(void);
bool DS18B20_ReadTemperature(int16_t *temp_x10);

#endif /* __DS18B20_H__ */
