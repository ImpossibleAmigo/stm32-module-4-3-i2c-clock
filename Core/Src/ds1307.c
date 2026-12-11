#include "ds1307.h"

static uint8_t DS1307_BCDToDec(uint8_t val) {
    return (uint8_t)(((val >> 4) * 10U) + (val & 0x0FU));
}

static uint8_t DS1307_DecToBCD(uint8_t val) {
    return (uint8_t)(((val / 10U) << 4) | (val % 10U));
}

HAL_StatusTypeDef DS1307_Init(I2C_HandleTypeDef *hi2c) {
    return HAL_I2C_IsDeviceReady(hi2c, DS1307_I2C_ADDR, 3U, DS1307_I2C_TIMEOUT_MS);
}

bool DS1307_IsRunning(I2C_HandleTypeDef *hi2c) {
    uint8_t sec_reg = 0x80U;
    if (HAL_I2C_Mem_Read(hi2c, DS1307_I2C_ADDR, DS1307_REG_SECONDS,
                         I2C_MEMADD_SIZE_8BIT, &sec_reg, 1U, DS1307_I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }
    return ((sec_reg & 0x80U) == 0U);
}

HAL_StatusTypeDef DS1307_SetDateTime(I2C_HandleTypeDef *hi2c, const DS1307_DateTime_t *dt) {
    uint8_t buf[7];

    buf[0] = DS1307_DecToBCD(dt->seconds) & 0x7FU; /* Bit 7 = 0 (CH=0, oscillator ON) */
    buf[1] = DS1307_DecToBCD(dt->minutes) & 0x7FU;
    buf[2] = DS1307_DecToBCD(dt->hours) & 0x3FU;   /* Bit 6 = 0 (24h mode) */
    buf[3] = DS1307_DecToBCD(dt->day_of_week) & 0x07U;
    buf[4] = DS1307_DecToBCD(dt->date) & 0x3FU;
    buf[5] = DS1307_DecToBCD(dt->month) & 0x1FU;
    buf[6] = DS1307_DecToBCD((uint8_t)(dt->year % 100U));

    return HAL_I2C_Mem_Write(hi2c, DS1307_I2C_ADDR, DS1307_REG_SECONDS,
                             I2C_MEMADD_SIZE_8BIT, buf, sizeof(buf), DS1307_I2C_TIMEOUT_MS);
}

HAL_StatusTypeDef DS1307_GetDateTime(I2C_HandleTypeDef *hi2c, DS1307_DateTime_t *dt) {
    uint8_t buf[7];
    HAL_StatusTypeDef status;

    status = HAL_I2C_Mem_Read(hi2c, DS1307_I2C_ADDR, DS1307_REG_SECONDS,
                              I2C_MEMADD_SIZE_8BIT, buf, sizeof(buf), DS1307_I2C_TIMEOUT_MS);
    if (status != HAL_OK) {
        return status;
    }

    dt->seconds     = DS1307_BCDToDec(buf[0] & 0x7FU);
    dt->minutes     = DS1307_BCDToDec(buf[1] & 0x7FU);
    dt->hours       = DS1307_BCDToDec(buf[2] & 0x3FU);
    dt->day_of_week = DS1307_BCDToDec(buf[3] & 0x07U);
    dt->date        = DS1307_BCDToDec(buf[4] & 0x3FU);
    dt->month       = DS1307_BCDToDec(buf[5] & 0x1FU);
    dt->year        = (uint16_t)(2000U + DS1307_BCDToDec(buf[6]));

    return HAL_OK;
}

const char *DS1307_GetDayName(uint8_t day_of_week) {
    static const char *const days[8] = {
        "???", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
    };
    if (day_of_week < 1U || day_of_week > 7U) {
        return days[0];
    }
    return days[day_of_week];
}
