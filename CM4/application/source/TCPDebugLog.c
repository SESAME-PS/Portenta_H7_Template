/*
    This file has been modified to suite the application of the portenta board.

    All rights reserved.

    FreeRTOS V9.0.0 - Copyright (C) 2016 Real Time Engineers Ltd.
    All rights reserved

    VISIT http://www.FreeRTOS.org TO ENSURE YOU ARE USING THE LATEST VERSION.

    This file is part of the FreeRTOS distribution.

    FreeRTOS is free software; you can redistribute it and/or modify it under
    the terms of the GNU General Public License (version 2) as published by the
    Free Software Foundation >>!AND MODIFIED BY!<< the FreeRTOS exception.

    ***************************************************************************
    >>!   NOTE: The modification to the GPL is included to allow you to     !<<
    >>!   distribute a combined work that includes FreeRTOS without being   !<<
    >>!   obliged to provide the source code for proprietary components     !<<
    >>!   outside of the FreeRTOS kernel.                                   !<<
    ***************************************************************************

    FreeRTOS is distributed in the hope that it will be useful, but WITHOUT ANY
    WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
    FOR A PARTICULAR PURPOSE.  Full license text is available on the following
    link: http://www.freertos.org/a00114.html

    ***************************************************************************
     *                                                                       *
     *    FreeRTOS provides completely free yet professionally developed,    *
     *    robust, strictly quality controlled, supported, and cross          *
     *    platform software that is more than just the market leader, it     *
     *    is the industry's de facto standard.                               *
     *                                                                       *
     *    Help yourself get started quickly while simultaneously helping     *
     *    to support the FreeRTOS project by purchasing a FreeRTOS           *
     *    tutorial book, reference manual, or both:                          *
     *    http://www.FreeRTOS.org/Documentation                              *
     *                                                                       *
    ***************************************************************************

    http://www.FreeRTOS.org/FAQHelp.html - Having a problem?  Start by reading
    the FAQ page "My application does not run, what could be wrong?".  Have you
    defined configASSERT()?

    http://www.FreeRTOS.org/support - In return for receiving this top quality
    embedded software for free we request you assist our global community by
    participating in the support forum.

    http://www.FreeRTOS.org/training - Investing in training allows your team to
    be as productive as possible as early as possible.  Now you can receive
    FreeRTOS training directly from Richard Barry, CEO of Real Time Engineers
    Ltd, and the world's leading authority on the world's leading RTOS.

    http://www.FreeRTOS.org/plus - A selection of FreeRTOS ecosystem products,
    including FreeRTOS+Trace - an indispensable productivity tool, a DOS
    compatible FAT file system, and our tiny thread aware UDP/IP stack.

    http://www.FreeRTOS.org/labs - Where new FreeRTOS products go to incubate.
    Come and try FreeRTOS+TCP, our new open source TCP/IP stack for FreeRTOS.

    http://www.OpenRTOS.com - Real Time Engineers ltd. license FreeRTOS to High
    Integrity Systems ltd. to sell under the OpenRTOS brand.  Low cost OpenRTOS
    licenses offer ticketed support, indemnification and commercial middleware.

    http://www.SafeRTOS.com - High Integrity Systems also provide a safety
    engineered and independently SIL3 certified version for use in safety and
    mission critical applications that require provable dependability.

    1 tab == 4 spaces!
*/

/* Standard includes. */
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <TCPDebugLog.h>

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

/* FreeRTOS+TCP includes. */
#include "FreeRTOS_IP.h"
#include "FreeRTOS_Sockets.h"

#include "TCPIP.h"

#include "application_config.h"

/* Dimensions the buffer into which string outputs can be placed. */
#define debugMAX_OUTPUT_SIZE	DEBUG_MAX_MESSAGE_SIZE

/* DEL acts as a backspace. */
#define cmdASCII_DEL		( 0x7F )

/* The maximum time to wait for a closing socket to close. */
// #define cmdSHUTDOWN_DELAY	( pdMS_TO_TICKS( 5000 ) )

static TaskHandle_t         xCreatedAppTCPDebugCLITask;

// TCP Debug Queue Handle
QueueHandle_t TCPDebugQueueHandle;

/*
 * The task that runs FreeRTOS+CLI.
 */
static void prvTCPDebugConsoleTask( void *pvParameters );

/*-----------------------------------------------------------*/

/*
 * Various buffers used by the command line interpreter.
 */
static char cOutputString[ debugMAX_OUTPUT_SIZE ];

/* Const messages output by the command console. */
static const char * const pcWelcomeMessage = "Portenta debug output.\r\n";

/**
 * \brief Create OS task for console input/output
 */
void task_app_TCP_Debug_Log_create(void)
{
    /* Create the task that handles the CLI. */
    if (xTaskCreate(
            prvTCPDebugConsoleTask, 
            TCP_DEBUG_LOG_TASK_NAME, 
            TCP_DEBUG_LOG_TASK_STACK_SIZE, 
            ( void * ) TCP_DEBUG_LOG_PORT, 
            TCP_DEBUG_LOG_TASK_PRIORITY, 
            &xCreatedAppTCPDebugCLITask)
        != pdPASS) {
        while (1) {
            ;
        }
    }
}


void prvTCPDebugConsoleTask( void *pvParameters )
{
    int32_t lSent;
    BaseType_t xQueueRead;
    struct freertos_sockaddr xClient;
    Socket_t xListeningSocket, xConnectedSocket;
    socklen_t xSize = sizeof( xClient );

    memset( cOutputString, 0x00, debugMAX_OUTPUT_SIZE );

    for( ;; )
    {
        /* Attempt to open the socket.  The port number is passed in the task
        parameter.  The strange casting is to remove compiler warnings on 32-bit
        machines.  NOTE:  The FREERTOS_SO_REUSE_LISTEN_SOCKET option is used,
        so the listening and connecting socket are the same - meaning only one
        connection will be accepted at a time, and that xListeningSocket must
        be created on each iteration. */
        xListeningSocket = prvOpenTCPServerSocket( ( uint16_t ) ( ( uint32_t ) pvParameters ) & 0xffffUL );

        /* Nothing for this task to do if the socket cannot be created. */
        if( xListeningSocket == FREERTOS_INVALID_SOCKET )
        {
            vTaskDelete( NULL );
        }

        /* Wait for an incoming connection. */
        xConnectedSocket = FreeRTOS_accept( xListeningSocket, &xClient, &xSize );

        /* The FREERTOS_SO_REUSE_LISTEN_SOCKET option is set, so the
        connected and listening socket should be the same socket. */
        configASSERT( xConnectedSocket == xListeningSocket );

        /* Send the welcome message. */
        lSent = FreeRTOS_send( xConnectedSocket,  ( void * ) pcWelcomeMessage,  strlen( pcWelcomeMessage ), 0 );

        /* Process the socket as long as it remains connected. */
        while( lSent >= 0 )
        {
            /* Read Data from the Debug Queue. */
            xQueueRead = xQueueReceive( TCPDebugQueueHandle, cOutputString, portMAX_DELAY );

            if( xQueueRead == pdPASS )
            {
                /* Send the string received from the queue. */
                lSent = FreeRTOS_send( xConnectedSocket, cOutputString,  strlen( ( const char * ) cOutputString ), 0 );

                // clear buffer
                memset( cOutputString, 0x00, debugMAX_OUTPUT_SIZE );
            }
            else
            {
                /* Socket closed? */
                break;
            }
        }

        /* Close the socket correctly. */
        prvGracefulShutdown( xListeningSocket );
    }
}

// This must be used from a task only
BaseType_t print_debug(char *string)
{
    #if ( TCP_DEBUG_LOG_TASK_CREATE == 1)
        BaseType_t ret = pdFAIL;
        char debugString[DEBUG_MAX_MESSAGE_SIZE];
        // clear buffer
        memset( debugString, 0x00, DEBUG_MAX_MESSAGE_SIZE );

        if (TCPDebugQueueHandle != NULL)
        {
            sprintf(debugString, string);
            /* Block time of 0 says don't block if the queue is already full.
                Check the value returned by xQueueSend() to know if the message
                was sent to the queue successfully. */
            ret = xQueueSendToBack( TCPDebugQueueHandle, ( void * ) debugString, ( TickType_t ) 0 );
        }
        return ret;
    #else
        return pdFAIL;
    #endif
}
/*-----------------------------------------------------------*/






