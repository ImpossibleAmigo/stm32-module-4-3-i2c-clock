#include "ds18b20.h"

#define DS18B20_CMD_SKIP_ROM        0xCCU
#define DS18B20_CMD_CONVERT_T       0x44U
#define DS18B20_CMD_READ_SCRATCHPAD 0xBEU

static uint32_t dwt_cycles_per_us = 100U;

static void DWT_Delay_Init(void) {
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    dwt_cycles_per_us = HAL_RCC_GetHCLKFreq() / 1000000U;
    if (dwt_cycles_per_us == 0U) {
        dwt_cycles_per_us = 1U;
    }
}

static void DWT_Delay_us(uint32_t us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * dwt_cycles_per_us;
    while ((DWT->CYCCNT - start) < ticks) {
        /* busy wait */
    }
}

static bool OneWire_Reset(void) {
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
    DWT_Delay_us(480U);
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
    DWT_Delay_us(70U);

    bool present = (HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN) == GPIO_PIN_RESET);
    DWT_Delay_us(410U);
    return present;
}

static void OneWire_WriteBit(uint8_t bit) {
    __disable_irq();
    if (bit != 0U) {
        HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
        DWT_Delay_us(6U);
        HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
        DWT_Delay_us(64U);
    } else {
        HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
        DWT_Delay_us(60U);
        HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
        DWT_Delay_us(10U);
    }
    __enable_irq();
}

static uint8_t OneWire_ReadBit(void) {
    uint8_t bit;
    __disable_irq();
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET);
    DWT_Delay_us(6U);
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);
    DWT_Delay_us(9U);
    bit = (HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN) == GPIO_PIN_SET) ? 1U : 0U;
    DWT_Delay_us(55U);
    __enable_irq();
    return bit;
}

static void OneWire_WriteByte(uint8_t byte) {
    for (uint8_t i = 0U; i < 8U; i++) {
        OneWire_WriteBit(byte & 0x01U);
        byte >>= 1;
    }
}

static uint8_t OneWire_ReadByte(void) {
    uint8_t byte = 0U;
    for (uint8_t i = 0U; i < 8U; i++) {
        if (OneWire_ReadBit() != 0U) {
            byte |= (uint8_t)(1U << i);
        }
    }
    return byte;
}

static uint8_t DS18B20_CRC8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0U;
    for (uint8_t i = 0U; i < len; i++) {
        uint8_t inbyte = data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            uint8_t mix = (crc ^ inbyte) & 0x01U;
            crc >>= 1;
            if (mix != 0U) {
                crc ^= 0x8CU;
            }
            inbyte >>= 1;
        }
    }
    return crc;
}

void DS18B20_Init(void) {
    DWT_Delay_Init();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = DS18B20_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DS18B20_PORT, &GPIO_InitStruct);
}

bool DS18B20_StartConversion(void) {
    if (!OneWire_Reset()) {
        return false;
    }
    OneWire_WriteByte(DS18B20_CMD_SKIP_ROM);
    OneWire_WriteByte(DS18B20_CMD_CONVERT_T);
    return true;
}

bool DS18B20_ReadTemperature(int16_t *temp_x10) {
    uint8_t scratchpad[9];

    if (!OneWire_Reset()) {
        return false;
    }
    OneWire_WriteByte(DS18B20_CMD_SKIP_ROM);
    OneWire_WriteByte(DS18B20_CMD_READ_SCRATCHPAD);

    for (uint8_t i = 0U; i < 9U; i++) {
        scratchpad[i] = OneWire_ReadByte();
    }

    if (DS18B20_CRC8(scratchpad, 8U) != scratchpad[8]) {
        return false;
    }

    int16_t raw = (int16_t)(((uint16_t)scratchpad[1] << 8) | scratchpad[0]);
    int32_t scaled = (int32_t)raw * 10;
    if (scaled >= 0) {
        *temp_x10 = (int16_t)((scaled + 8) / 16);
    } else {
        *temp_x10 = (int16_t)((scaled - 8) / 16);
    }
    return true;
}
