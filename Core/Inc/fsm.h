#ifndef FSM_H
#define FSM_H

#include <stdint.h>

typedef enum
{
    STATE_INIT = 0,
    STATE_NORMAL,
    STATE_WARNING,
    STATE_CRITICAL,
    STATE_EMERGENCY_FAULT
} SystemState_t;

void FSM_Init(void);
void FSM_Update(uint16_t gas_ppm, uint8_t estop_active, uint8_t reset_request);
SystemState_t FSM_GetState(void);

#endif
