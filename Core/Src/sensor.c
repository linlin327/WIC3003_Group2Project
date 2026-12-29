/*
 * WIC3003 - Option 1 Capstone Project
 * Part 1: ADC & Sensor Monitoring
 * Responsible: DU LINLIN
 */
 
 #include "sensor.h"
 #include "adc.h"
 
 #define SAMPLE_INTERVAL_MS 100U
 #define FILTER_SIZE 4U
 
 #define ADC_MAX_VALUE 4095.0f
 #define ADC_VERF 3.3f
 #define MAX_GAS_PPM 500.0f
 
 #define WARNING_ENTER_V 1.0f
 #define WARNING_EXIT_V 0.792f
 #define CRITICAL_ENTER_V 2.3f
 #define CRITICAL_EXIT_V 2.2f
 
 static volatile uint16_t irq_adc_value = 0U;
 static volatile uint8_t irq_data_ready = 0U;
 static volatile uint8_t adc_busy = 0U;
 
 static uint16_t raw_adc = 0U;
 static uint16_t filtered_adc = 0U;
 static uint16_t filter_buffer[FILTER_SIZE] = {0U};
 static uint32_t filter_sum = 0U;
 static uint8_t filter_index = 0U;
 static uint8_t filter_started = 0U;
 static volatile uint8_t sensor_ok = 0U;
 static uint32_t last_sample_ms = 0U;
 static SensorLevel_t sensor_level = SENSOR_NORMAL;
 
 static void Sensor_ProcessReading(uint16_t value){
	 raw_adc = value;
	 
	 //first sample initialization
	 if (filter_started == 0U){
		 for (uint8_t i = 0U; i < FILTER_SIZE; i++){
			 filter_buffer[i] = value;
		 }
		 filter_sum = (uint32_t)value * FILTER_SIZE;
		 filter_started = 1U;
	 } 
	 //circular buffer
	 else{
		 filter_sum -= filter_buffer[filter_index];
		 filter_buffer[filter_index] = value;
		 filter_sum += value;
		 filter_index = (filter_index + 1U) & 3U;
	 }
	 
	 //averaging
	 filtered_adc = (uint16_t)(filter_sum >> 2);
	 float voltage = Sensor_GetVoltage();
	 
	 switch (sensor_level){
		 case SENSOR_NORMAL:
				if (voltage > CRITICAL_ENTER_V)
					sensor_level = SENSOR_CRITICAL;
				else if(voltage >= WARNING_ENTER_V)
					sensor_level = SENSOR_WARNING;
				
				break;
			
		 case SENSOR_WARNING:
				if (voltage > CRITICAL_ENTER_V)
					sensor_level = SENSOR_CRITICAL;
				else if (voltage < WARNING_ENTER_V)
					sensor_level = SENSOR_NORMAL;
				
				break;
				
		 case SENSOR_CRITICAL:
				if (voltage < CRITICAL_EXIT_V){
					if (voltage < WARNING_EXIT_V)
						sensor_level = SENSOR_NORMAL;
					else
						sensor_level = SENSOR_WARNING;
				}
				break;
				
			default:
				sensor_level = SENSOR_CRITICAL;
				break;
	 }
 }
 
 //initialize sensor
 void Sensor_Init(void){
	 irq_adc_value = 0U;
	 irq_data_ready = 0U;
	 adc_busy = 0U;
	 
	 raw_adc = 0U;
	 filtered_adc = 0U;
	 filter_sum = 0U;
	 filter_index = 0U;
	 filter_started = 0U;
	 
	 sensor_level = SENSOR_NORMAL;
	 last_sample_ms = HAL_GetTick();

//ADC calibration	 
	 sensor_ok =
			(HAL_ADCEx_Calibration_Start(
					&hadc1, ADC_SINGLE_ENDED) == HAL_OK) ? 1U : 0U;
 }
 
 //non-blocking sensor update
 void Sensor_Update(uint32_t now_ms){
	 if (sensor_ok == 0U)
		 return;
	 
	 if (irq_data_ready != 0U){
		 uint16_t sample = 0U;
		 uint8_t have_sample = 0U;
		 
		 uint32_t previous_irq_state = __get_PRIMASK();
		 __disable_irq();
		 
		 if (irq_data_ready != 0U){
			 sample = irq_adc_value;
			 irq_data_ready = 0U;
			 have_sample = 1U;
		 } 
		 
		 if (previous_irq_state == 0U)
			  __enable_irq();
		 
		 if (have_sample != 0U)
			 Sensor_ProcessReading(sample);
	 }
	 
	 //non-blocking timing
	 if ((now_ms - last_sample_ms) >= SAMPLE_INTERVAL_MS && adc_busy == 0U){
		 last_sample_ms = now_ms;
		 adc_busy = 1U;
		 
		 if (HAL_ADC_Start_IT(&hadc1) != HAL_OK){
			 adc_busy = 0U;
			 sensor_ok = 0U;
		 }
	 }
 }
 
 //interrupt callback
 void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc){
		if (hadc->Instance == ADC1){
			irq_adc_value = (uint16_t)HAL_ADC_GetValue(hadc);
			irq_data_ready = 1U;
			adc_busy = 0U;
		}
 }
 
 //error callback
 void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc){
	 if (hadc->Instance == ADC1){
		 adc_busy = 0U;
		 sensor_ok = 0U;
	 }
 }
 
 //public functions
 uint16_t Sensor_GetRawADC(void){
	 return raw_adc;
 }
 
 uint16_t Sensor_GetFilteredADC(void){
	 return filtered_adc;
 }
 
 float Sensor_GetVoltage(void){
	 return ((float)filtered_adc * ADC_VERF) / ADC_MAX_VALUE;
 }
 
 float Sensor_GetGasPPM(void){
	 return Sensor_GetVoltage() * (MAX_GAS_PPM / ADC_VERF);
 }
 
 SensorLevel_t Sensor_GetLevel(void){
	 if (sensor_ok == 0U || filter_started == 0U)
		 return SENSOR_CRITICAL;
	 
	 return sensor_level;
 }
 