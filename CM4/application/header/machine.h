/*
 * machine.h
 * 
 * State machine task, this is responsible for all state trsnsitions in the system.
 * 
 * Created: 2/17/2021 9:45:24 AM
 *  Author: Sofian.jafar
 */ 


#ifndef MACHINE_H_
#define MACHINE_H_

#include "apptypes.h"
#include "FreeRTOS.h"
#include "task.h"

// Task handle
extern TaskHandle_t    xCreatedMachineTask;

void            task_app_machine_create(void);

machine_state_t get_machine_state(void);
const char *    get_machine_state_string(void);

#endif /* MACHINE_H_ */