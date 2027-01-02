WIC3003 Group 2 - Integrated Working Draft
===========================================

Integration base: latest group project ZIP (main(4)).

Included in this draft:
- Part 1: existing ADC and Sensor modules (PA3 / ADC1_IN8).
- Part 2: existing Motor module for SG90 360-degree continuous-rotation servo
  (PA6 / TIM3_CH1, 50 Hz PWM).
- Part 3: existing Alarm module (PC13 EXTI13, LEDs and buzzer).
- Part 4: FSM and UART command/telemetry integration.

Important integration choices:
- UART uses USART3 on PD8/PD9 at 115200 baud because that is what the group's
  current .ioc and generated project configure. This replaces the earlier
  standalone LPUART1 integration in this combined draft.
- UART command: send RESET followed by LF or CRLF.
- RESET only clears an emergency latch after the physical E-stop input is
  released (PC13 reads RESET).
- The sensor module currently converts voltage to a nominal 0..500 ppm using
  a linear placeholder mapping. This is NOT a calibrated gas concentration
  conversion. Confirm sensor model and calibration before relying on ppm
  thresholds as real measurements.
- The servo pulse values (1500/1600/1650/2000 us) are initial values. Calibrate
  the actual neutral/stop pulse of the individual continuous-rotation servo.

Before hardware use:
1. Verify the exact Nucleo board and pinout. The .ioc targets STM32L552ZET6Q.
2. Verify PA6 is physically available and connected to servo signal.
3. Use a suitable external regulated 5V supply for the servo; connect grounds
   together. Do not power the servo from an MCU GPIO.
4. Confirm E-stop wiring and polarity: this project assumes PC13 active-high
   with pulldown and released=LOW.
5. Check buzzer/LED electrical requirements and resistors/transistor driver.
6. Build in Keil and resolve any target/package-specific errors.
7. Test with the servo unloaded first; verify STOP pulse before allowing motion.

Validation status:
- Files have been statically combined.
- This archive has NOT been compiled in the user's Keil environment or tested
  on the physical board. Do not report it as hardware-verified.
