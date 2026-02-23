/*
 * FOC.c
 *
 *  Created on: Nov 22, 2024
 *      Author: Gabe
 */

#include "FOC.h"

//Initialize FOC

void FOC_init(FOC_Properties *foc, float kp_id, float ki_id, float kp_iq, float ki_iq, float pwm_max_val, float battery_voltage){

	//Initialize Phase Current
	foc->Ia = 0;
	foc->Ib = 0;
	foc->Ic = 0;

	//initialize battery voltage
	foc->battery_voltage = battery_voltage;

	//Initialize Clarke and Park Transform
	foc->Ialpha = 0.0f;
	foc->Ibeta = 0.0f;
	foc->Iq = 0.0f;
	foc->Id = 0.0f;

	//Initialize reference value
	foc->IdReference = 0.0f;
	foc->IqReference = 0.0f;

	//Initialize PID Controller
	PI_Init(&foc->IdPI, kp_id, ki_id, foc->battery_voltage, -foc->battery_voltage);
	PI_Init(&foc->IqPI, kp_iq, ki_iq, foc->battery_voltage, -foc->battery_voltage);

	//Initialize voltage commands
	foc->Vd = 0.0f;
	foc->Vq = 0.0f;
	foc->Valpha = 0.0f;
	foc->Vbeta = 0.0f;
	foc->Va = 0.0f;
	foc->Vb = 0.0f;
	foc->Vc = 0.0f;

	//Initialize PWM_Duty Cycle
	foc->PWM_A = 0.0f;
	foc->PWM_B = 0.0f;
	foc->PWM_C = 0.0f;

	//PWM_Value
	foc->Highest_PWM_Val = 0.0f;

	//Initialize MAX PWM
	foc->Max_PWM_Val = pwm_max_val+1;

	//Initialize Electrical Angle
	foc->thetaAngle = 0.0f;

	//ElectricaAngleInRadian
	foc->thetaAngleRad = 0.0f;

	//Initialize FOC Phase Sector
	foc->SVM_Sector = 0;;
}

void FOC_UpdateCurrent(FOC_Properties *foc, float Ia, float Ib, float Ic, float thetaAngle){
	//Ia + Ib + Ic = 0
	if(foc->Highest_PWM_Val == foc->PWM_A){
		foc->Ia = Ib + Ic;
		foc->Ib = -Ib;
		foc->Ic = -Ic;
	}
	else if(foc->Highest_PWM_Val == foc->PWM_B){
		foc->Ia = -Ia;
		foc->Ib = Ia + Ic;
		foc->Ic = -Ic;
	}
	else if(foc->Highest_PWM_Val == foc->PWM_C){
		foc->Ia = -Ia;
		foc->Ib = -Ib;
		foc->Ic = Ia + Ib;
	}
	else{
		foc->Ia = Ia;
		foc->Ib = Ib;
		foc->Ic = Ic;
	}

	//convert encoder angle to ThetaAngleRad
	foc->thetaAngle = thetaAngle;
	foc->thetaAngleRad = foc->thetaAngle * DEG_2_RAD;
}

void FOC_ClarkeTransform(FOC_Properties *foc){
	foc->Ialpha = foc->Ia;
	foc->Ibeta = (foc->Ia + 2.0f * foc->Ib) / SQRT3;
}

void FOC_ParkTransform(FOC_Properties *foc){
	foc->Id = foc->Ialpha * cosf(foc->thetaAngleRad) + foc->Ibeta * sinf(foc->thetaAngleRad);
	foc->Iq = -1.0 * foc->Ialpha * sinf(foc->thetaAngleRad) + foc->Ibeta * cosf(foc->thetaAngleRad);
}

void FOC_PIDControl(FOC_Properties *foc, float dt){
	foc->Vd = PI_Calculation(&foc->IdPI, foc->IdReference, foc->Id, dt);
	foc->Vq = PI_Calculation(&foc->IqPI, foc->IqReference, foc->Iq, dt);
}

void FOC_InvParkTransform(FOC_Properties *foc){
	foc->Valpha = foc->Vd * cosf(foc->thetaAngleRad) - foc->Vq * sinf(foc->thetaAngleRad);
	foc->Vbeta = foc->Vd * sinf(foc->thetaAngleRad) + foc->Vq * cosf(foc->thetaAngleRad);
}

void FOC_InvClarkeTransform(FOC_Properties *foc){
	foc->Va = foc->Valpha;
	foc->Vb = -0.5 * foc->Valpha + 0.8660254037844386 * foc->Vbeta;
	foc->Vc = -0.5 * foc->Valpha - 0.8660254037844386 * foc->Vbeta;
}

void FOC_SVPWM(FOC_Properties *foc){
	float half_pwm = foc->Max_PWM_Val / 2.0;

	//Normalize the Voltage by the battery voltage
	foc->Va = fminf(fmaxf(foc->Va,foc->battery_voltage*-1.0),foc->battery_voltage);
	foc->Vb = fminf(fmaxf(foc->Vb,foc->battery_voltage*-1.0),foc->battery_voltage);
	foc->Vc = fminf(fmaxf(foc->Vc,foc->battery_voltage*-1.0),foc->battery_voltage);

	//SVPWM
	foc->PWM_A = (uint16_t)fmaxf(fminf(((foc->Va / foc->battery_voltage) * 500.0) + half_pwm, 4000), 0);
	foc->PWM_B = (uint16_t)fmaxf(fminf(((foc->Vb / foc->battery_voltage) * 500.0) + half_pwm, 4000), 0);
	foc->PWM_C = (uint16_t)fmaxf(fminf(((foc->Vc / foc->battery_voltage) * 500.0) + half_pwm, 4000), 0);

//	//SVPWM
//	foc->PWM_A = (uint16_t)fmaxf(fminf((foc->Va * 500.0) + half_pwm, 4000), 0);
//	foc->PWM_B = (uint16_t)fmaxf(fminf((foc->Vb * 500.0) + half_pwm, 4000), 0);
//	foc->PWM_C = (uint16_t)fmaxf(fminf((foc->Vc * 500.0) + half_pwm, 4000), 0);

	//Finding the Highest Value PWM Phase
	foc->Highest_PWM_Val = fmaxf(fmaxf(foc->PWM_A, foc->PWM_B), foc->PWM_C);
}

void FOC_Current_Control(FOC_Properties *foc, float current_set_point, float batt_volt,
		float Ia, float Ib, float Ic, float thetaAngle, float dt)
{
	foc->IqReference = current_set_point;
	foc->battery_voltage = batt_volt;
	FOC_UpdateCurrent(foc, Ia, Ib, Ic, thetaAngle);
	FOC_ClarkeTransform(foc);
	FOC_ParkTransform(foc);
	FOC_PIDControl(foc, dt);
	FOC_InvParkTransform(foc);
	FOC_InvClarkeTransform(foc);
	FOC_SVPWM(foc);
}

void DLPF_Init(DLPF *filter, float alpha){
	filter->result = 0.0f;
	filter->alpha = alpha;
}

float DLPF_Get_Result(DLPF *filter, uint16_t raw_value){
	float new_value = (float)raw_value;
	filter->result = filter->alpha * new_value + (1.0f - filter->alpha) * filter->result;
	return filter->result;
}
