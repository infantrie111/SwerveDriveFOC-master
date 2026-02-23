/*
 * FOC.h
 *
 *  Created on: Nov 22, 2024
 *      Author: Gabe
 */

#ifndef SRC_FOC_H_
#define SRC_FOC_H_

#include "PID.h"
#include <stdint.h>
#include <math.h>

//Define

#define PI 3.145
#define SQRT3 1.73205080757f
#define DEG_2_RAD 0.01745329251994
#define RAD_2_DEG	57.2957795130823208

typedef struct{

	//Phase Current
	float Ia;
	float Ib;
	float Ic;

	//Battery voltage
	float battery_voltage;

	//Clarke Transform Properties
	float Ialpha;
	float Ibeta;

	//Park Transform Properties
	float Id;
	float Iq;

	//Reference values
	float IdReference;
	float IqReference;

	//Output Voltage;
	float Vd;
	float Vq;

	//Output inv Park
	float Valpha;
	float Vbeta;

	//Output inv Clarke
	float Va;
	float Vb;
	float Vc;

	//PWM Duty For Each Phase
	uint16_t PWM_A;
	uint16_t PWM_B;
	uint16_t PWM_C;

	//Highest PWM Value;
	uint16_t Highest_PWM_Val;

	//MAX PWM VALUE
	uint16_t Max_PWM_Val;

	//Electrical Angle
	float thetaAngle;
	float thetaAngleRad;

	//Phase Sector
	uint8_t SVM_Sector;

	//PID Controllers
	PI_Properties IdPI;
	PI_Properties IqPI;

} FOC_Properties;

typedef struct{
	float result;
	float alpha;
} DLPF;

void FOC_init(FOC_Properties *foc, float kp_id, float ki_id, float kp_iq, float ki_iq, float pwm_max_val, float battery_voltage);
void FOC_UpdateCurrent(FOC_Properties *foc, float Ia, float Ib, float Ic, float thetaAngle);
void FOC_ClarkeTransform(FOC_Properties *foc);
void FOC_ParkTransform(FOC_Properties *foc);
void FOC_PIDControl(FOC_Properties *foc, float dt);
void FOC_InvParkTransform(FOC_Properties *foc);
void FOC_InvClarkeTransform(FOC_Properties *foc);
void FOC_SVPWM(FOC_Properties *foc);
void FOC_Current_Control(FOC_Properties *foc, float current_set_point, float batt_volt, float Ia, float Ib, float Ic, float thetaAngle, float dt);

void DLPF_Init(DLPF *filter, float alpha);
float DLPF_Get_Result(DLPF *filter, uint16_t raw_value);

#endif /* SRC_FOC_H_ */
