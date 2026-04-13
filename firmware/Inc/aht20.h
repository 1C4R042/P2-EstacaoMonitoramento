/**
 * @file aht20.h
 * @brief Driver para o sensor AHT20 via I2C (baseado em ControllersTech).
 * @author Icaro Freitas
 * @date 2026
 */
#ifndef INC_AHT20_H_
#define INC_AHT20_H_

#include "stm32f4xx_hal.h"

#define AHT20_ADDRESS  (0x38 << 1)

void AHT20_Init(I2C_HandleTypeDef *hi2c);
void AHT20_Measure(I2C_HandleTypeDef *hi2c, float *Temperature, float *Humidity);

#endif
