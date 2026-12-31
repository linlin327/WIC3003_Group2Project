#include "alarm.h"

#define DEBOUNCE_TIME_MS       200U
#define WARNING_PERIOD_MS      1000U
#define WARNING_BEEP_MS        150U
#define CRITICAL_PERIOD_MS     500U
#define FAULT_PERIOD_MS        400U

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

void Alarm_SetMode(AlarmMode_t mode)
{
    if ((mode < ALARM_MODE_NORMAL) || (mode > ALARM_MODE_FAULT))
    {
        return;
    }

    if (emergency_stop_active == 0U && alarm_mode != mode)
    {
        alarm_mode = mode;
        pattern_start_ms = HAL_GetTick();
    }
}

uint8_t Alarm_IsEmergencyStopActive(void)
{
    return emergency_stop_active;
}

/* Call this after the FSM has checked that the system is safe to restart. */
void Alarm_ClearEmergencyStop(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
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

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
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
        }
    }
}

void Alarm_Update(uint32_t now_ms)
{
    uint32_t elapsed = now_ms - pattern_start_ms;
    uint32_t phase;
    uint8_t output_on;

    if (emergency_stop_active != 0U && alarm_mode != ALARM_MODE_FAULT)
    {
        alarm_mode = ALARM_MODE_FAULT;
        pattern_start_ms = now_ms;
        elapsed = 0U;
    }

    switch (alarm_mode)
    {
        case ALARM_MODE_NORMAL:
            Alarm_AllOff();
            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_SET);
            break;

        case ALARM_MODE_WARNING:
            phase = elapsed % WARNING_PERIOD_MS;
            output_on = (phase < (WARNING_PERIOD_MS / 2U)) ? 1U : 0U;

            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin,
                              (phase < WARNING_BEEP_MS) ? GPIO_PIN_SET : GPIO_PIN_RESET);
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
            phase = elapsed % FAULT_PERIOD_MS;
            output_on = (phase < (FAULT_PERIOD_MS / 2U)) ? 1U : 0U;

            HAL_GPIO_WritePin(LED_GREEN_GPIO_Port, LED_GREEN_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_BLUE_GPIO_Port, LED_BLUE_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(LED_RED_GPIO_Port, LED_RED_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin,
                              output_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
            break;
    }
}
