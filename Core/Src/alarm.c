/*
 * WIC3003 Group 2 - Part 3: EXTI & Alarm System
 *
 * Emergency stop: PC13 / EXTI13 (rising edge)
 * LEDs: Green PC7, Blue PB7, Red PA9
 * Active buzzer: PB3
 */

#include "alarm.h"
#include "motor.h"

#define DEBOUNCE_TIME_MS          200U

/* Warning: blue LED full cycle = 500 ms (2 Hz). */
#define WARNING_LED_PERIOD_MS     500U
/* Warning: short chirp once every 2 seconds. */
#define WARNING_BEEP_PERIOD_MS   2000U
#define WARNING_BEEP_ON_MS        150U

/* Critical: red LED and buzzer full cycle = 200 ms (5 Hz). */
#define CRITICAL_PERIOD_MS        200U

/*
 * Fault: change the active LED every 250 ms (4 alternations/second).
 * Red and blue are never on at the same time.
 */
#define FAULT_ALTERNATE_MS        250U

static volatile uint8_t emergency_stop_active = 0U;
static volatile uint8_t button_edge_seen = 0U;
static volatile uint32_t last_button_edge_ms = 0U;

static AlarmMode_t alarm_mode = ALARM_MODE_NORMAL;
static uint32_t pattern_start_ms = 0U;

static void Alarm_AllOff(void)
{
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
}

void Alarm_Init(void)
{
    emergency_stop_active = 0U;
    button_edge_seen = 0U;
    last_button_edge_ms = 0U;
    alarm_mode = ALARM_MODE_NORMAL;
    pattern_start_ms = HAL_GetTick();

    Alarm_AllOff();
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
}

/* Called by the FSM to select NORMAL, WARNING, CRITICAL or FAULT. */
void Alarm_SetMode(AlarmMode_t mode)
{
    if ((mode < ALARM_MODE_NORMAL) || (mode > ALARM_MODE_FAULT))
    {
        return;
    }

    /* A latched emergency stop always has priority over normal alarm modes. */
    if ((emergency_stop_active == 0U) && (alarm_mode != mode))
    {
        alarm_mode = mode;
        pattern_start_ms = HAL_GetTick();
    }
}

uint8_t Alarm_IsEmergencyStopActive(void)
{
    return emergency_stop_active;
}

/*
 * Call only after the FSM has confirmed that recovery is safe and the
 * physical E-Stop button has been released.
 *
 * This clears the Part 3 alarm latch. Part 4 must also call
 * Motor_ClearEmergency() to clear the separate motor lock.
 */
void Alarm_ClearEmergencyStop(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    /* PC13 is pulled down; RESET means the active-high button is released. */
    if (HAL_GPIO_ReadPin(E_STOP_GPIO_Port, E_STOP_Pin) != GPIO_PIN_RESET)
    {
        if (primask == 0U)
        {
            __enable_irq();
        }
        return;
    }

    emergency_stop_active = 0U;
    button_edge_seen = 0U;
    last_button_edge_ms = 0U;
    alarm_mode = ALARM_MODE_NORMAL;
    pattern_start_ms = HAL_GetTick();

    if (primask == 0U)
    {
        __enable_irq();
    }

    Alarm_AllOff();
    HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
}

/*
 * STM32L5 HAL rising-edge callback.
 * Keep this ISR short: debounce, latch the emergency and stop the motor.
 * Do not add HAL_Delay() or LED/buzzer pattern handling here.
 */
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == E_STOP_Pin)
    {
        uint32_t now_ms = HAL_GetTick();

        if ((button_edge_seen == 0U) ||
            ((uint32_t)(now_ms - last_button_edge_ms) >= DEBOUNCE_TIME_MS))
        {
            button_edge_seen = 1U;
            last_button_edge_ms = now_ms;
            emergency_stop_active = 1U;

            /* Immediate motor stop required by the Part 2 interface. */
            Motor_EmergencyStop();
        }
    }
}

/*
 * Call repeatedly from the main loop, e.g. Alarm_Update(HAL_GetTick()).
 * All LED and buzzer patterns are non-blocking.
 */
void Alarm_Update(uint32_t now_ms)
{
    uint32_t elapsed;
    uint32_t phase;
    uint8_t output_on;

    if ((emergency_stop_active != 0U) && (alarm_mode != ALARM_MODE_FAULT))
    {
        alarm_mode = ALARM_MODE_FAULT;
        pattern_start_ms = now_ms;
    }

    elapsed = now_ms - pattern_start_ms;

    switch (alarm_mode)
    {
        case ALARM_MODE_NORMAL:
            Alarm_AllOff();
            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
            break;

        case ALARM_MODE_WARNING:
            phase = elapsed % WARNING_LED_PERIOD_MS;
            output_on = (phase < (WARNING_LED_PERIOD_MS / 2U)) ? 1U : 0U;

            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);

            phase = elapsed % WARNING_BEEP_PERIOD_MS;
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin,
                              (phase < WARNING_BEEP_ON_MS) ?
                              GPIO_PIN_SET : GPIO_PIN_RESET);
            break;

        case ALARM_MODE_CRITICAL:
            phase = elapsed % CRITICAL_PERIOD_MS;
            output_on = (phase < (CRITICAL_PERIOD_MS / 2U)) ? 1U : 0U;

            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            break;

        case ALARM_MODE_FAULT:
        default:
            phase = elapsed % (FAULT_ALTERNATE_MS * 2U);
            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin,
                              (phase < FAULT_ALTERNATE_MS) ?
                              GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin,
                              (phase >= FAULT_ALTERNATE_MS) ?
                              GPIO_PIN_SET : GPIO_PIN_RESET);
            /* Fault specification requests alternating LEDs; buzzer is off. */
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
            break;
    }
}
