/*
 * WIC3003 - Option 1 Capstone Project
 * Part 2: PWM & Servo Motor Control (exhaust fan)
 * Responsible: ZANNAT UL FERDOUS
 *
 * - 50 Hz PWM on TIM3_CH1 (PA6), configured by CubeMX in tim.c
 * - fan speed levels STOP / LOW / MEDIUM / HIGH
 * - emergency motor stop that is safe to call from the EXTI13 ISR
 * - non-blocking timing with HAL_GetTick() deltas, no HAL_Delay()
 */

#include "motor.h"
#include "tim.h"

#define SELFTEST_MS 1000U       /* INIT: spin slowly for 1 s, then stop */

/* written by the E-Stop ISR and read by the main loop -> volatile */
static volatile uint8_t motor_locked = 0U;
static volatile uint16_t current_us = MOTOR_PULSE_STOP_US;
static volatile MotorSpeed_t motor_speed = MOTOR_STOP;
static volatile uint8_t selftest_active = 0U;
static volatile uint8_t selftest_done = 0U;

static uint32_t selftest_start_ms = 0U;   //main loop only

/* pulse width and speed % for each level, index = MotorSpeed_t */
static const uint16_t speed_pulse_us[4] = {
	MOTOR_PULSE_STOP_US, MOTOR_PULSE_LOW_US,
	MOTOR_PULSE_MEDIUM_US, MOTOR_PULSE_HIGH_US
};
static const uint8_t speed_percent[4] = {0U, 20U, 40U, 100U};

//start the 50 Hz PWM with the fan stopped
void Motor_Init(void){
	motor_locked = 0U;
	current_us = MOTOR_PULSE_STOP_US;
	motor_speed = MOTOR_STOP;
	selftest_active = 0U;
	selftest_done = 0U;

	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, MOTOR_PULSE_STOP_US);
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

//set the fan speed: writes the new pulse width into CCR1 straight away
void Motor_SetSpeed(MotorSpeed_t speed){
	if (speed > MOTOR_HIGH)
		speed = MOTOR_STOP;           //invalid value -> safe state

	//critical section: stop the E-Stop ISR from firing between the
	//lock check and the CCR1 write, which would overwrite its 1.50 ms
	uint32_t previous_irq_state = __get_PRIMASK();
	__disable_irq();

	if (motor_locked == 0U){          //ignored while E-Stop is latched
		motor_speed = speed;
		current_us = speed_pulse_us[speed];
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, current_us);
	}

	if (previous_irq_state == 0U)
		__enable_irq();
}

//non-blocking update, call on every pass of while(1)
//ends the INIT self test after 1 s using HAL_GetTick() delta timing
void Motor_Update(uint32_t now_ms){
	if (selftest_active != 0U && (now_ms - selftest_start_ms) >= SELFTEST_MS){
		selftest_active = 0U;
		selftest_done = 1U;
		Motor_SetSpeed(MOTOR_STOP);
	}
}

//called from the EXTI13 E-Stop interrupt (Part 3)
//only variable and register writes, finishes in well under 1 us
void Motor_EmergencyStop(void){
	motor_locked = 1U;
	motor_speed = MOTOR_STOP;           //reported speed matches the stop

	//cancel a running INIT self test so its 1 s timer cannot act later;
	//it is marked as finished so the FSM does not wait for it forever
	selftest_active = 0U;
	selftest_done = 1U;

	//turn CCR1 preload off so the new value is used at once, without
	//resetting the counter (no cut or stretched pulse), then write 1.50 ms
	TIM3->CCMR1 &= ~TIM_CCMR1_OC1PE;
	TIM3->CCR1 = MOTOR_PULSE_STOP_US;   //1.50 ms = 0 rpm
	current_us = MOTOR_PULSE_STOP_US;
}

//called when UART receives "RESET" (Part 4)
void Motor_ClearEmergency(void){
	uint32_t previous_irq_state = __get_PRIMASK();
	__disable_irq();

	motor_locked = 0U;
	motor_speed = MOTOR_STOP;          //fan is already at 1.50 ms, stays
	                                   //stopped until the FSM sets a speed
	TIM3->CCMR1 |= TIM_CCMR1_OC1PE;    //preload back on for normal updates

	if (previous_irq_state == 0U)
		__enable_irq();
}

//STATE_INIT power-on self test: slow spin for 1 s, then stop
void Motor_StartSelfTest(void){
	selftest_done = 0U;
	selftest_active = 1U;
	selftest_start_ms = HAL_GetTick();
	Motor_SetSpeed(MOTOR_LOW);
}

uint8_t Motor_SelfTestDone(void){
	return selftest_done;
}

//public getters for the FSM and UART telemetry
uint8_t Motor_IsLocked(void){
	return motor_locked;
}

uint16_t Motor_GetPulseUs(void){
	return current_us;
}

uint8_t Motor_GetSpeedPercent(void){
	if (motor_locked != 0U)
		return 0U;
	return speed_percent[motor_speed];
}

MotorSpeed_t Motor_GetSpeed(void){
	return motor_speed;
}
