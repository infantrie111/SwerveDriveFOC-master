/*
 * AS5600.h
 *
 *  Created on: Nov 21, 2024
 *      Author: Gabe
 */

#ifndef AS5600_H_
#define AS5600_H_

#include "stm32f4xx_hal.h"  // Adjust based on your STM32 family

#define AS5600_I2C_ADDR			(0x36 << 1) // Shifted address for STM32 HAL
// Function Prototypes
HAL_StatusTypeDef AS5600_ReadAngle(I2C_HandleTypeDef *hi2c, uint16_t *angle);
HAL_StatusTypeDef AS5600_ReadRawAngle(I2C_HandleTypeDef *hi2c, uint16_t *raw_angle);
HAL_StatusTypeDef AS5600_DMA_ReadRawAngle(I2C_HandleTypeDef *hi2c, uint8_t *buffer);
HAL_StatusTypeDef AS5600_ConditionCheck(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef AS5600_Test(I2C_HandleTypeDef *hi2c, uint16_t *test_angle);
float AS5600_DMA_Callback_ReadRawAngle(uint8_t *buffer);

#endif /* AS5600_H_ */
