/*
 * WIC3003 - Option 1
 * Part 1: ADC & Sensor Monitoring
 * Author: DU LINLIN
 */
 
 #ifndef SENSOR_H
 #define SENSOR_H
 
 #include <stdint.h>
 
 typedef enum{
	 SENSOR_NORMAL = 0,
	 SENSOR_WARNING,
	 SENSOR_CRITICAL
 }SensorLevel_t;
 
 void Sensor_Init(void);
 void Sensor_Update(uint32_t now_ms);
 uint16_t Sensor_GetRawADC(void);
 uint16_t Sensor_GetFilteredADC(void);
 float Sensor_GetVoltage(void);
 float Sensor_GetGasPPM(void);
 SensorLevel_t Sensor_GetLevel(void);
 
 #endif /* SENSOR.H */