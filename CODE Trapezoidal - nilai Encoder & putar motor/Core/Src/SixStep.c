/*
 * SixStep.c
 *
 *  Created on: Oct 24, 2025
 *  Six-Step Commutation for BLDC Motor Control
 */

#include "SixStep.h"

/**
 * @brief Initialize Six-Step commutation controller
 */
void SixStep_Init(SixStep_Properties *sixstep, uint8_t pole_pairs, uint16_t pwm_max) {
    sixstep->pole_pairs = pole_pairs;
    sixstep->pwm_max = pwm_max;
    sixstep->pwm_center = pwm_max / 2;
    
    sixstep->mechanical_angle = 0.0f;
    sixstep->electrical_angle = 0.0f;
    sixstep->current_sector = 1;
    
    sixstep->duty_cycle = 0.0f;
    sixstep->pwm_amplitude = 0;
    
    sixstep->PWM_A = sixstep->pwm_center;
    sixstep->PWM_B = sixstep->pwm_center;
    sixstep->PWM_C = sixstep->pwm_center;
    
    sixstep->direction = 1;  // Default forward direction
}

/**
 * @brief Update mechanical angle and calculate electrical angle
 */
void SixStep_UpdateAngle(SixStep_Properties *sixstep, float mechanical_angle) {
    // Store mechanical angle (0-360 degrees)
    sixstep->mechanical_angle = mechanical_angle;
    
    // Calculate electrical angle
    // Electrical angle = mechanical angle × pole pairs
    sixstep->electrical_angle = mechanical_angle * (float)sixstep->pole_pairs;
    
    // Normalize electrical angle to 0-360 range
    while (sixstep->electrical_angle >= 360.0f) {
        sixstep->electrical_angle -= 360.0f;
    }
    while (sixstep->electrical_angle < 0.0f) {
        sixstep->electrical_angle += 360.0f;
    }
}

/**
 * @brief Calculate current commutation sector based on electrical angle
 * Six-step commutation divides 360° electrical into 6 sectors of 60° each
 * 
 * Sector 1: 0° - 60°
 * Sector 2: 60° - 120°
 * Sector 3: 120° - 180°
 * Sector 4: 180° - 240°
 * Sector 5: 240° - 300°
 * Sector 6: 300° - 360°
 */
void SixStep_CalculateSector(SixStep_Properties *sixstep) {
    float angle = sixstep->electrical_angle;
    
    if (angle >= 0.0f && angle < 60.0f) {
        sixstep->current_sector = 1;
    } else if (angle >= 60.0f && angle < 120.0f) {
        sixstep->current_sector = 2;
    } else if (angle >= 120.0f && angle < 180.0f) {
        sixstep->current_sector = 3;
    } else if (angle >= 180.0f && angle < 240.0f) {
        sixstep->current_sector = 4;
    } else if (angle >= 240.0f && angle < 300.0f) {
        sixstep->current_sector = 5;
    } else {
        sixstep->current_sector = 6;
    }
}

/**
 * @brief Set duty cycle for motor control
 */
void SixStep_SetDutyCycle(SixStep_Properties *sixstep, float duty_cycle) {
    // Clamp duty cycle to valid range
    if (duty_cycle > 1.0f) duty_cycle = 1.0f;
    if (duty_cycle < -1.0f) duty_cycle = -1.0f;
    
    sixstep->duty_cycle = duty_cycle;
    
    // Calculate PWM amplitude based on duty cycle
    // Amplitude is the deviation from center PWM value
    sixstep->pwm_amplitude = (int16_t)(duty_cycle * (float)sixstep->pwm_center);
}

/**
 * @brief Set motor direction
 */
void SixStep_SetDirection(SixStep_Properties *sixstep, int8_t direction) {
    if (direction >= 0) {
        sixstep->direction = 1;
    } else {
        sixstep->direction = -1;
    }
}

/**
 * @brief Generate PWM values for six-step commutation
 * 
 * Six-step commutation pattern (Forward direction):
 * Sector 1: A=HIGH, B=LOW,  C=OFF  (A+, B-)
 * Sector 2: A=HIGH, B=OFF,  C=LOW  (A+, C-)
 * Sector 3: A=OFF,  B=HIGH, C=LOW  (B+, C-)
 * Sector 4: A=LOW,  B=HIGH, C=OFF  (B+, A-)
 * Sector 5: A=LOW,  B=OFF,  C=HIGH (C+, A-)
 * Sector 6: A=OFF,  B=LOW,  C=HIGH (C+, B-)
 * 
 * HIGH = pwm_center + pwm_amplitude
 * LOW  = pwm_center - pwm_amplitude
 * OFF  = pwm_center (floating/neutral)
 */
void SixStep_Commutate(SixStep_Properties *sixstep) {
    int32_t pwm_high_temp = (int32_t)sixstep->pwm_center + (int32_t)sixstep->pwm_amplitude;
    int32_t pwm_low_temp = (int32_t)sixstep->pwm_center - (int32_t)sixstep->pwm_amplitude;
    
    // Clamp PWM values to valid range
    if (pwm_high_temp > (int32_t)sixstep->pwm_max) pwm_high_temp = (int32_t)sixstep->pwm_max;
    if (pwm_low_temp < 0) pwm_low_temp = 0;
    
    uint16_t pwm_high = (uint16_t)pwm_high_temp;
    uint16_t pwm_low = (uint16_t)pwm_low_temp;
    uint16_t pwm_off = sixstep->pwm_center;
    
    uint8_t sector = sixstep->current_sector;
    
    // Apply direction reversal if needed
    if (sixstep->direction < 0) {
        // Reverse direction by inverting sector sequence
        // Sector mapping: 1->6, 2->5, 3->4, 4->3, 5->2, 6->1
        sector = 7 - sector;
    }
    
    // Apply six-step commutation pattern
    switch (sector) {
        case 1:  // A+, B-
            sixstep->PWM_A = pwm_high;
            sixstep->PWM_B = pwm_low;
            sixstep->PWM_C = pwm_off;
            break;
            
        case 2:  // A+, C-
            sixstep->PWM_A = pwm_high;
            sixstep->PWM_B = pwm_off;
            sixstep->PWM_C = pwm_low;
            break;
            
        case 3:  // B+, C-
            sixstep->PWM_A = pwm_off;
            sixstep->PWM_B = pwm_high;
            sixstep->PWM_C = pwm_low;
            break;
            
        case 4:  // B+, A-
            sixstep->PWM_A = pwm_low;
            sixstep->PWM_B = pwm_high;
            sixstep->PWM_C = pwm_off;
            break;
            
        case 5:  // C+, A-
            sixstep->PWM_A = pwm_low;
            sixstep->PWM_B = pwm_off;
            sixstep->PWM_C = pwm_high;
            break;
            
        case 6:  // C+, B-
            sixstep->PWM_A = pwm_off;
            sixstep->PWM_B = pwm_low;
            sixstep->PWM_C = pwm_high;
            break;
            
        default:
            // Safety: set all to center if invalid sector
            sixstep->PWM_A = pwm_off;
            sixstep->PWM_B = pwm_off;
            sixstep->PWM_C = pwm_off;
            break;
    }
}

/**
 * @brief Complete six-step control update
 */
void SixStep_Update(SixStep_Properties *sixstep, float mechanical_angle, float duty_cycle) {
    // Update angle and calculate electrical angle
    SixStep_UpdateAngle(sixstep, mechanical_angle);
    
    // Calculate current sector
    SixStep_CalculateSector(sixstep);
    
    // Set duty cycle
    SixStep_SetDutyCycle(sixstep, duty_cycle);
    
    // Generate PWM values
    SixStep_Commutate(sixstep);
}

/**
 * @brief Stop motor (set all PWM to center/neutral)
 */
void SixStep_Stop(SixStep_Properties *sixstep) {
    sixstep->PWM_A = sixstep->pwm_center;
    sixstep->PWM_B = sixstep->pwm_center;
    sixstep->PWM_C = sixstep->pwm_center;
    sixstep->duty_cycle = 0.0f;
    sixstep->pwm_amplitude = 0;
}
