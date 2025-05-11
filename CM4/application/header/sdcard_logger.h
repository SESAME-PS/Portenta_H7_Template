/*
 * sdcard_logger.h
 *
 *  Created on: Jul 4, 2024
 *      Author: skjaf
 */

#ifndef SDCARD_LOGGER_H_
#define SDCARD_LOGGER_H_

#include <FreeRTOS.h>
#include "task.h"

extern TaskHandle_t xCreatedAppSDCardLoggerTask;

// Messages that can be sent to the task using the notifications
typedef enum
{
    sdcard_logger_message_new_log            ,
    sdcard_logger_message_new_file
} sdcard_logger_message_t;
// message size
#define xsdcard_logger_message_SIZE   ( sizeof(sdcard_logger_message_t) )

void task_app_sdcard_logger_create();


#endif /* SDCARD_LOGGER_H_ */
