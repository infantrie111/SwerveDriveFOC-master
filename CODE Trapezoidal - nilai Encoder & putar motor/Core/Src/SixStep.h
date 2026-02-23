/*
 * SixStep.h
 *
 *  Created on: Oct 24, 2025
 *  Six-Step Commutation for BLDC Motor Control
 */

#ifndef SRC_SIXSTEP_H_
#define SRC_SIXSTEP_H_

#include <stdint.h>
#include <math.h>

// Six-Step Commutation Properties
typedef struct {
    // Motor parameters
    uint8_t pole_pairs;           // Number of pole pairs
    
    // Current angle and sector
    float mechanical_angle;        // Mechanical angle in degrees (0-360)
    float electrical_angle;        // Electrical angle in degrees (0-360)
    uint8_t current_sector;        // Current commutation sector (1-6)
    
    // PWM settings
    uint16_t pwm_max;              // Maximum PWM value (e.g., 4095 for 12-bit)
    uint16_t pwm_center;           // Center PWM value (typically pwm_max/2)
    
    // Control variables
    float duty_cycle;              // Duty cycle (0.0 to 1.0)
    int16_t pwm_amplitude;         // PWM amplitude for commutation
    
    // PWM outputs for each phase
    uint16_t PWM_A;
    uint16_t PWM_B;
    uint16_t PWM_C;
    
    // Direction control
    int8_t direction;              // 1 for forward, -1 for reverse
    
} SixStep_Properties;

// Function prototypes

/**
 * @brief Initialize Six-Step commutation controller
 * @param sixstep: Pointer to SixStep_Properties structure
 * @param pole_pairs: Number of motor pole pairs
 * @param pwm_max: Maximum PWM value
 */
void SixStep_Init(SixStep_Properties *sixstep, uint8_t pole_pairs, uint16_t pwm_max);

/**
 * @brief Update mechanical angle and calculate electrical angle
 * @param sixstep: Pointer to SixStep_Properties structure
 * @param mechanical_angle: Current mechanical angle in degrees (0-360)
 */
void SixStep_UpdateAngle(SixStep_Properties *sixstep, float mechanical_angle);

/**
 * @brief Calculate current commutation sector based on electrical angle
 * @param sixstep: Pointer to SixStep_Properties structure
 */
void SixStep_CalculateSector(SixStep_Properties *sixstep);

/**
 * @brief Set duty cycle for motor control
 * @param sixstep: Pointer to SixStep_Properties structure
 * @param duty_cycle: Duty cycle value (0.0 to 1.0)
 */
void SixStep_SetDutyCycle(SixStep_Properties *sixstep, float duty_cycle);

/**
 * @brief Set motor direction
 * @param sixstep: Pointer to SixStep_Properties structure
 * @param direction: 1 for forward, -1 for reverse
 */
void SixStep_SetDirection(SixStep_Properties *sixstep, int8_t direction);

/**
 * @brief Generate PWM values for six-step commutation
 * @param sixstep: Pointer to SixStep_Properties structure
 */
void SixStep_Commutate(SixStep_Properties *sixstep);

/**
 * @brief Complete six-step control update (angle, sector, commutation)
 * @param sixstep: Pointer to SixStep_Properties structure
 * @param mechanical_angle: Current mechanical angle in degrees
 * @param duty_cycle: Duty cycle value (0.0 to 1.0)
 */
void SixStep_Update(SixStep_Properties *sixstep, float mechanical_angle, float duty_cycle);

/**
 * @brief Stop motor (set all PWM to center/neutral)
 * @param sixstep: Pointer to SixStep_Properties structure
 */
void SixStep_Stop(SixStep_Properties *sixstep);

#endif /* SRC_SIXSTEP_H_ */
