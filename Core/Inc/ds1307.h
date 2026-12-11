#ifndef __DS1307_H__
#define __DS1307_H__

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define DS1307_I2C_ADDR         (0x68U << 1)
#define DS1307_REG_SECONDS      0x00U
#define DS1307_I2C_TIMEOUT_MS   100U

typedef struct {
    uint8_t seconds;     /* 0..59 */
    uint8_t minutes;     /* 0..59 */
    uint8_t hours;       /* 0..23 (24-hour format) */
    uint8_t day_of_week; /* 1 = Mon .. 7 = Sun */
    uint8_t date;        /* 1..31 */
    uint8_t month;       /* 1..12 */
    uint16_t year;       /* 2000..2099 */
} DS1307_DateTime_t;

HAL_StatusTypeDef DS1307_Init(I2C_HandleTypeDef *hi2c);
bool DS1307_IsRunning(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef DS1307_SetDateTime(I2C_HandleTypeDef *hi2c, const DS1307_DateTime_t *dt);
HAL_StatusTypeDef DS1307_GetDateTime(I2C_HandleTypeDef *hi2c, DS1307_DateTime_t *dt);
const char *DS1307_GetDayName(uint8_t day_of_week);

#endif /* __DS1307_H__ */
