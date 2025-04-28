/*
 * logger.h
 * 
 * This is a FreeRTOS task that gets triggered using FreeRTOS timer to store a log of the ADC readings
 * 
 * Created: 2/14/2021 3:00:39 PM
 *  Author: Sofian
 */ 


#ifndef LOGGER_H_
#define LOGGER_H_

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"

/* app includes. */
#include "apptypes.h"

// Task handles
extern TaskHandle_t     xCreatedLoggerTask;
extern TaskHandle_t     xCreatedLogDumpTask;

void            task_app_logger_create(void);
void            task_app_log_dump_create(void);

logger_state_t  get_logger_state(void);
const char *    get_logger_state_string(void);

#endif /* LOGGER_H_ */