/*
 * regulator.h
 * 
 * Regualtion task, responsible for regulating I_HV in standby mode and I_GUN in TRIG mode
 * 
 * Created: 1/10/2019 1:56:47 PM
 *  Author: Sofian.jafar
 */ 


#ifndef REGULATOR_H_
#define REGULATOR_H_

#include "apptypes.h"
#include "FreeRTOS.h"
#include "task.h"

// Task handle
extern TaskHandle_t        xCreatedRegulatorTask;

void                task_app_regulator_create(void);

regulator_state_t   get_regulator_state(void);
const char *        get_regulator_state_string(void);

#endif /* REGULATOR_H_ */