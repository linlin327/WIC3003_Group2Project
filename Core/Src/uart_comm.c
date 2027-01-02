#include "uart_comm.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

#define UART_RX_BUFFER_SIZE 32U
#define UART_TX_BUFFER_SIZE 96U

static uint8_t rx_byte;
static char rx_buffer[UART_RX_BUFFER_SIZE];
static volatile uint8_t rx_index = 0U;
static volatile uint8_t rx_line_ready = 0U;
static volatile uint8_t reset_request = 0U;
static char tx_buffer[UART_TX_BUFFER_SIZE];
static volatile uint8_t tx_busy = 0U;

void UART_Comm_Init(void)
{
    rx_index = 0U;
    rx_line_ready = 0U;
    reset_request = 0U;
    tx_busy = 0U;
    memset(rx_buffer, 0, sizeof(rx_buffer));

    (void)HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)
    {
        if (rx_line_ready == 0U)
        {
            if (rx_byte == '\n')
            {
                rx_buffer[rx_index] = '\0';
                rx_line_ready = 1U;
            }
            else if (rx_byte != '\r')
            {
                if (rx_index < (UART_RX_BUFFER_SIZE - 1U))
                    rx_buffer[rx_index++] = (char)rx_byte;
                else
                {
                    rx_index = 0U;
                    memset(rx_buffer, 0, sizeof(rx_buffer));
                }
            }
        }
        (void)HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U);
    }
}

void UART_Comm_Process(void)
{
    char command[UART_RX_BUFFER_SIZE] = {0};
    uint8_t ready = 0U;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (rx_line_ready != 0U)
    {
        memcpy(command, rx_buffer, sizeof(command));
        command[sizeof(command) - 1U] = '\0';
        rx_index = 0U;
        rx_line_ready = 0U;
        memset(rx_buffer, 0, sizeof(rx_buffer));
        ready = 1U;
    }

    if (primask == 0U)
        __enable_irq();

    if ((ready != 0U) && (strcmp(command, "RESET") == 0))
        reset_request = 1U;
}

uint8_t UART_Comm_GetResetRequest(void)
{
    uint8_t request;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    request = reset_request;
    reset_request = 0U;
    if (primask == 0U)
        __enable_irq();
    return request;
}

static const char *UART_Comm_StateName(SystemState_t state)
{
    switch (state)
    {
        case STATE_INIT: return "INIT";
        case STATE_NORMAL: return "NORMAL";
        case STATE_WARNING: return "WARNING";
        case STATE_CRITICAL: return "CRITICAL";
        case STATE_EMERGENCY_FAULT: return "EMERGENCY_FAULT";
        default: return "UNKNOWN";
    }
}

void UART_Comm_SendTelemetry(uint16_t gas_ppm, SystemState_t state, uint8_t estop_active)
{
    int length;
    if (tx_busy != 0U)
        return;

    length = snprintf(tx_buffer, sizeof(tx_buffer),
                      "GAS=%u,STATE=%s,ESTOP=%u\r\n",
                      (unsigned int)gas_ppm, UART_Comm_StateName(state),
                      (unsigned int)estop_active);
    if ((length <= 0) || ((unsigned int)length >= sizeof(tx_buffer)))
        return;

    tx_busy = 1U;
    if (HAL_UART_Transmit_IT(&hlpuart1, (uint8_t *)tx_buffer, (uint16_t)length) != HAL_OK)
        tx_busy = 0U;
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)
        tx_busy = 0U;
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == LPUART1)
    {
        tx_busy = 0U;
        (void)HAL_UART_Receive_IT(&hlpuart1, &rx_byte, 1U);
    }
}
