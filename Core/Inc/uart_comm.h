#ifndef UART_COMM_H
#define UART_COMM_H

#include <stdint.h>
#include "fsm.h"

void UART_Comm_Init(void);
void UART_Comm_Process(void);
uint8_t UART_Comm_GetResetRequest(void);
void UART_Comm_SendTelemetry(uint16_t gas_ppm, SystemState_t state, uint8_t estop_active);

#endif
