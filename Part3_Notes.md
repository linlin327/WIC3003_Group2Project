# Part 3 – EXTI & Alarm System

## Hardware assignments

| Function | MCU pin | Configuration |
|---|---|---|
| Emergency stop button | PC13 / EXTI13 | Rising-edge interrupt, pull-down |
| Green LED | PC7 | Output |
| Blue LED | PB7 | Output |
| Red LED | PA9 | Output |
| Active buzzer | PB3 | Output |

The EXTI13 IRQ is configured at NVIC priority 0 in `gpio.c`.

## Alarm behaviour

| Mode | LED behaviour | Buzzer behaviour |
|---|---|---|
| NORMAL | Green LED continuously ON; blue/red OFF | OFF |
| WARNING | Blue LED flashes at 2 Hz (500 ms full on/off cycle) | 150 ms chirp every 2 seconds |
| CRITICAL | Red LED flashes at 5 Hz (200 ms full on/off cycle) | ON/OFF at 5 Hz, synchronised with red LED |
| EMERGENCY FAULT | Red and blue LEDs alternate; active LED changes every 250 ms (4 alternations per second) | OFF |

All patterns are non-blocking and are updated by `Alarm_Update(now_ms)` from the main loop.

## Emergency stop handling

`HAL_GPIO_EXTI_Rising_Callback()` handles PC13. It applies a 200 ms software debounce interval. On a valid edge it:

1. Latches `emergency_stop_active`.
2. Calls `Motor_EmergencyStop()` directly from the interrupt callback.
3. Lets `Alarm_Update()` switch the visual indication to EMERGENCY FAULT.

The ISR does not use `HAL_Delay()` and does not update the LED/buzzer patterns.

## Module API

- `Alarm_Init()` – initialise the alarm state and set the green LED on.
- `Alarm_SetMode(mode)` – select NORMAL, WARNING, CRITICAL or FAULT.
- `Alarm_Update(now_ms)` – update the LED and buzzer outputs; call repeatedly in `while (1)`.
- `Alarm_IsEmergencyStopActive()` – return the emergency-stop latch state.
- `Alarm_ClearEmergencyStop()` – clear the Part 3 latch only after the FSM confirms safe recovery and PC13 reads low (button released).

## Integration notes

- Call `Alarm_Init()` after `MX_GPIO_Init()`.
- Call `Alarm_Update(HAL_GetTick())` repeatedly from the main loop.
- Include `motor.h` in `alarm.c`; the Part 2 PR provides `Motor_EmergencyStop()`.
- The Part 3 alarm latch and Part 2 motor lock are separate. During a safe reset, Part 4 must coordinate both `Alarm_ClearEmergencyStop()` and `Motor_ClearEmergency()`.
- Part 4 should not issue motor speed commands while `Alarm_IsEmergencyStopActive()` is non-zero.

## Verification status

The source was reviewed for timing arithmetic and interface consistency against the currently open Part 2 PR. A Keil/ARMCLANG project build and on-board NUCLEO-L552ZE-Q test have **not** been performed in this environment. Those checks remain necessary after Part 2 is merged and the integrated project is built.

## Timing interpretation

“Fault LEDs alternate at 4 Hz” is implemented as four LED changes per second: red is on for 250 ms, then blue is on for 250 ms, repeating. If the reviewer intended a 4 Hz complete red-blue-red-blue cycle instead, the interval should be adjusted to 125 ms per LED.
