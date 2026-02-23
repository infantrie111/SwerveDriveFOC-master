/*
 * AS5600.c
 *
 *  Created on: Nov 21, 2024
 *      Author: Gabe
 */

#include "AS5600.h"

// Read Angle (Processed)
HAL_StatusTypeDef AS5600_ReadAngle(I2C_HandleTypeDef *hi2c, uint16_t *angle) {
    uint8_t data[2] = {0};
    uint8_t reg = 0x0E; // Angle register address

    // Write register address
    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(hi2c, AS5600_I2C_ADDR, &reg, 1, HAL_MAX_DELAY);
    if (status != HAL_OK) return status;

    // Read 2 bytes of angle data
    status = HAL_I2C_Master_Receive(hi2c, AS5600_I2C_ADDR, data, 2, HAL_MAX_DELAY);
    if (status != HAL_OK) return status;

    // Combine MSB and LSB
    *angle = (data[0] << 8) | data[1];
    return HAL_OK;
}

// Read Raw Angle
HAL_StatusTypeDef AS5600_ReadRawAngle(I2C_HandleTypeDef *hi2c, uint16_t *angle_container){
	uint8_t buffer[2];
	uint8_t reg = 0x0C;

	//Read MSB and LSB and Return if Error
	HAL_StatusTypeDef status = HAL_I2C_Mem_Read(hi2c, AS5600_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buffer, 2, HAL_MAX_DELAY);
	if(status != HAL_OK) return status;

	// Combine MSB and LSB
	*angle_container = ((uint16_t)buffer[0] << 8) | buffer[1];
	return HAL_OK;

}

HAL_StatusTypeDef AS5600_DMA_ReadRawAngle(I2C_HandleTypeDef *hi2c, uint8_t *buffer){
	uint8_t reg = 0x0C;

	//Read MSB and LSB and Return if Error
	HAL_StatusTypeDef status = HAL_I2C_Mem_Read_DMA(hi2c, AS5600_I2C_ADDR, reg, I2C_MEMADD_SIZE_8BIT, (uint8_t*)buffer, 2);
	return status;  // Return the actual status
}

float AS5600_DMA_Callback_ReadRawAngle(uint8_t *buffer){
	float angle_container = ((uint16_t)buffer[0]<<8 | buffer[1]);
	return angle_container;
}

HAL_StatusTypeDef AS5600_ConditionCheck(I2C_HandleTypeDef *hi2c){
	HAL_StatusTypeDef ret = HAL_I2C_IsDeviceReady(hi2c, AS5600_I2C_ADDR, 10, 100);
	switch(ret){
		case HAL_OK:
			return HAL_OK;
		case HAL_ERROR :
			return HAL_ERROR;
		case HAL_BUSY:
			return HAL_BUSY;
		case HAL_TIMEOUT:
			return HAL_TIMEOUT;
		default:
			return HAL_ERROR;
	}
}

// Simple test function to verify AS5600 is working
HAL_StatusTypeDef AS5600_Test(I2C_HandleTypeDef *hi2c, uint16_t *test_angle) {
    // First check if device is ready
    HAL_StatusTypeDef status = AS5600_ConditionCheck(hi2c);
    if (status != HAL_OK) return status;
    
    // Try to read raw angle
    return AS5600_ReadRawAngle(hi2c, test_angle);
}
