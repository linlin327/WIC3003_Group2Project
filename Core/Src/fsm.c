
#include "main.h"
#include "fsm.h"
#include "motor.h"

static SystemState_t system_state = STATE_INIT;
static uint32_t state_entry_ms = 0U;

static void FSM_ChangeState(SystemState_t next)
{
    if (system_state != next)
    {
        system_state = next;
        state_entry_ms = HAL_GetTick();

        /* Start the motor self-test whenever the system enters INIT. */
        if (next == STATE_INIT)
        {
            Motor_StartSelfTest();
        }
    }
}

void FSM_Init(void)
{
    system_state = STATE_INIT;
    state_entry_ms = HAL_GetTick();

    /* Start power-on self-test. */
    Motor_StartSelfTest();
}

void FSM_Update(uint16_t gas_ppm, uint8_t estop_active, uint8_t reset_request)
{
    if (estop_active != 0U)
    {
        FSM_ChangeState(STATE_EMERGENCY_FAULT);
        return;
    }

    switch (system_state)
    {
        case STATE_INIT:
            /* Wait until the 1-second motor self-test is complete. */
            if (Motor_SelfTestDone() != 0U)
            {
                FSM_ChangeState(STATE_NORMAL);
            }
            break;

        case STATE_NORMAL:
            if (gas_ppm > 350U)
                FSM_ChangeState(STATE_CRITICAL);
            else if (gas_ppm >= 150U)
                FSM_ChangeState(STATE_WARNING);
            break;

        case STATE_WARNING:
            if (gas_ppm > 350U)
                FSM_ChangeState(STATE_CRITICAL);
            else if (gas_ppm < 120U)
                FSM_ChangeState(STATE_NORMAL);
            break;

        case STATE_CRITICAL:
            if (gas_ppm <= 350U)
                FSM_ChangeState((gas_ppm < 120U) ? STATE_NORMAL : STATE_WARNING);
            break;

        case STATE_EMERGENCY_FAULT:
            if (reset_request != 0U)
                FSM_ChangeState(STATE_INIT);
            break;

        default:
            FSM_ChangeState(STATE_EMERGENCY_FAULT);
            break;
    }
}

SystemState_t FSM_GetState(void)
{
    return system_state;
}
