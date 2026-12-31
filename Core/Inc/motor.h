/*
 * WIC3003 - Option 1 Capstone Project
 * Part 2: PWM & Servo Motor Control (exhaust fan)
 * Responsible: ZANNAT UL FERDOUS
 *
 * SG90 360 continuous servo on PA6 = TIM3_CH1 (set up in CubeMX, tim.c)
 * TIM3: 4 MHz / (PSC 3 + 1) = 1 MHz -> 1 us per count
 *       ARR 19999 -> 20 ms period = 50 Hz
 *       so CCR1 = pulse width in microseconds
 */

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

/* Pulse widths from the brief, Option 1 requirement 3 */
#define MOTOR_PULSE_STOP_US     1500U   /* 1.50 ms, stopped (NORMAL, E-Stop) */
#define MOTOR_PULSE_LOW_US      1600U   /* 1.60 ms, slow spin (INIT test)    */
#define MOTOR_PULSE_MEDIUM_US   1650U   /* 1.65 ms, 40% speed (WARNING)      */
#define MOTOR_PULSE_HIGH_US     2000U   /* 2.00 ms, 100% speed (CRITICAL)    */

typedef enum{
	MOTOR_STOP = 0,
	MOTOR_LOW,
	MOTOR_MEDIUM,
	MOTOR_HIGH
}MotorSpeed_t;

void Motor_Init(void);
void Motor_Update(uint32_t now_ms);
void Motor_SetSpeed(MotorSpeed_t speed);
void Motor_EmergencyStop(void);
void Motor_ClearEmergency(void);
void Motor_StartSelfTest(void);
uint8_t Motor_SelfTestDone(void);

uint8_t Motor_IsLocked(void);
uint16_t Motor_GetPulseUs(void);
uint8_t Motor_GetSpeedPercent(void);
MotorSpeed_t Motor_GetSpeed(void);

#endif /* MOTOR_H */
