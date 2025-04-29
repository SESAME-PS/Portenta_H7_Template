/*
 * ADC.h
 *
 * Reading ADC readings from shared memory
 * 
 * Created: 29/8/2021 2:47:36 PM
 *  Author: Sofian.jafar
 */ 


#ifndef ADC_H_
#define ADC_H_

#include "main.h"
#include "tim.h"

// Scaling factors for various measurements
extern volatile float    ADC_I_PS_scale, ADC_V_PS_scale;
extern volatile float    ADC_I_GUN_scale;

void  init_ADC(void);

void  copy_ADC_sample(uint16_t * address);

float read_ADC(uint32_t channel, uint32_t average_samples);

float read_I_FIL(void);
float read_V_FIL(void);
float read_I_HV(void);
float read_V_HV(void);
float read_I_GUN(void);

void  calibrate_ADC(void);

void  copy_calibration(void);

#endif /* ADC_H_ */
