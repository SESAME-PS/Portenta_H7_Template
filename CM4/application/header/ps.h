/*
 * ps.h
 * 
 * This is a FreeRTOS task that handles the Power Supply
 * 
 * Created: 2/15/2021 11:25:23 AM
 *  Author: Sofian.jafar
 */ 


#ifndef PS_H_
#define PS_H_

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"

#include "apptypes.h"

// Task handle
extern TaskHandle_t    xCreatedPsTask;

void            task_app_ps_create(void);

ps_state_t     get_ps_state(void);
const char *    get_ps_state_string(void);

#endif /* PS_H_ */