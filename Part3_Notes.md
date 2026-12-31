Part 3 – EXTI and Alarm System

The emergency stop input uses PC13 and EXTI13. In the current GPIO configuration, the input is triggered on a rising edge and has NVIC priority 0. ADC1_2 and USART3 use priority 2, so the emergency input can pre-empt those routine interrupts.

The EXTI callback checks that the interrupt came from PC13 and applies a 200 ms debounce interval. A valid press sets an emergency-stop flag. The callback does not contain delays or control the LEDs and buzzer; those outputs are updated by Alarm_Update() in the main loop using the HAL tick.

In normal operation, the green LED on PC7 stays on. In warning mode, the blue LED on PB7 flashes and the active buzzer on PB3 gives a short beep once per cycle. In critical mode, the red LED on PA9 and the buzzer flash together. An emergency stop changes the alarm to fault mode, where the red LED and buzzer flash faster. The emergency flag remains set until the FSM accepts recovery and the button has been released.

The module provides Alarm_Init(), Alarm_SetMode(), Alarm_Update(), Alarm_IsEmergencyStopActive() and Alarm_ClearEmergencyStop(). Call Alarm_Init() after MX_GPIO_Init(), and call Alarm_Update(HAL_GetTick()) repeatedly from the main loop. The FSM should check Alarm_IsEmergencyStopActive() before issuing motor commands and command the servo to its neutral pulse width of 1.50 ms while the emergency flag is set. Call Alarm_ClearEmergencyStop() only after the FSM has confirmed the required recovery conditions.

A host-side test using HAL stubs passed for the normal, warning, critical and fault outputs, the debounce interval, emergency latching and reset guard. Keil compilation and testing on the NUCLEO-L552ZE-Q have not yet been carried out.

GPIO assignments
PC13 – emergency stop input (EXTI13)
PC7 – green LED
PB7 – blue LED
PA9 – red LED
PB3 – active buzzer
