/*
 * PID.c
 *
 *  Created on: Nov 22, 2024
 *      Author: Gabe
 */

#include "PID.h"

void PID_Init(PID_Properties *pid, float kp, float ki, float kd, float MaxOutput, float MinOutput){
	pid->kp = kp;
	pid->ki = ki;
	pid->kd = kd;
	pid->MaxOutput = MaxOutput;
	pid->MinOutput = MinOutput;
	pid->SetPoint = 0;
	pid->integral = 0;
	pid->PrevError = 0;
}

float PID_Calculation (PID_Properties *pid, float SetPoint, float MeasuredValue, float dt){
	float error = SetPoint - MeasuredValue;

	//find Proportional
	float proportional = error * pid->kp;

	//find Integral
	pid->integral += error * dt;
	float integral = pid->ki * pid->integral;

	//find Derivative
	float derivative = pid->kd * (error - pid->PrevError) / dt;
	pid->PrevError = error;

	//float Output
	float output = proportional + integral + derivative;

	//Limit the PID
	if(output > pid->MaxOutput) output = pid->MaxOutput;
	if(output < pid->MinOutput) output = pid->MinOutput;

	return output;
}

void PID_Reset(PID_Properties *pid){
	pid->integral = 0.0f;
	pid->PrevError = 0.0f;
}

void PI_Init(PI_Properties *pi, float kp, float ki, float MaxOutput, float MinOutput){
	pi->kp = kp;
	pi->ki = ki;
	pi->MaxOutput = MaxOutput;
	pi->MinOutput = MinOutput;
	pi->SetPoint = 0;
	pi->integral = 0;
}

float PI_Calculation (PI_Properties *pi, float SetPoint, float MeasuredValue, float dt){
	float error = SetPoint - MeasuredValue;

	//find Proportional
	float proportional = error * pi->kp;

	//find Integral
	pi->integral += error * dt;
	float integral = pi->ki * pi->integral;

	//float Output
	float output = proportional + integral;

	//Limit the PI
	if(output > pi->MaxOutput) output = pi->MaxOutput;
	if(output < pi->MinOutput) output = pi->MinOutput;

	return output;
}

void PI_Reset(PI_Properties *pi){
	pi->integral = 0.0f;
}

