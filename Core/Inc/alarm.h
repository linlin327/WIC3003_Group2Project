#ifndef ALARM_H
#define ALARM_H

#include "main.h"
#include <stdint.h>

typedef enum
{
    ALARM_MODE_NORMAL = 0,
    ALARM_MODE_WARNING,
    ALARM_MODE_CRITICAL,
    ALARM_MODE_FAULT
} AlarmMode_t;

void Alarm_Init(void);
void Alarm_SetMode(AlarmMode_t mode);
void Alarm_Update(uint32_t now_ms);
uint8_t Alarm_IsEmergencyStopActive(void);
void Alarm_ClearEmergencyStop(void);

#endif /* ALARM_H */
