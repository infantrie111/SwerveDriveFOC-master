/*
 * PID.h
 *
 *  Created on: Nov 22, 2024
 *      Author: Gabe
 */

#ifndef SRC_PID_H_
#define SRC_PID_H_

#include <stdint.h>

//Define the PID properties with struct
typedef struct {
	float kp;
	float ki;
	float kd;
	float SetPoint;
	float integral;
	float PrevError;
	float MaxOutput;
	float MinOutput;
} PID_Properties;

typedef struct {
	float kp;
	float ki;
	float SetPoint;
	float integral;
	float MaxOutput;
	float MinOutput;
} PI_Properties;


void PID_Init(PID_Properties *pid, float kp, float ki, float kd, float MaxOutput, float MinOutput);
float PID_Calculation (PID_Properties *pid, float SetPoint, float MeasuredValue, float dt);
void PID_Reset(PID_Properties *pid);

void PI_Init(PI_Properties *pi, float kp, float ki, float MaxOutput, float MinOutput);
float PI_Calculation (PI_Properties *pi, float SetPoint, float MeasuredValue, float dt);
void PI_Reset(PI_Properties *pi);

#endif /* SRC_PID_H_ */
