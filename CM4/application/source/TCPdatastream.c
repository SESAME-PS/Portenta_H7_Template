/*
 * TCPdatastream.c
 *
 * Created: 3/22/2021 5:07:59 PM
 *  Author: Sofian
 */ 

#include "TCPdatastream.h"

/* Standard includes. */
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

/* FreeRTOS+TCP includes. */
#include "FreeRTOS_IP.h"
#include "FreeRTOS_Sockets.h"

#include "application_config.h"

#include "registers.h"
#include "parameters.h"
#include "application_commands.h"
#include "TCPIP.h"

/* Dimensions the buffer into which input packet is placed. [bytes] */
#define data_INPUT_SIZE	    6

/* Dimensions the buffer into which putput packet is placed. [bytes] */
#define data_OUTPUT_SIZE	5

/* Dimensions the buffer passed to the recv() call. [bytes] */
/* this should not exceed 4 */
#define SOCKET_INPUT_BUFFER_SIZE 10

/* DEL acts as a backspace. */
#define cmdASCII_DEL		( 0x7F )

static TaskHandle_t         xCreatedAppTCPdatastreamTask;

/*
 * The task that handles the datastream over tcp socket.
 */
static void prvTCPDatastreamTask( void *pvParameters );

/*-----------------------------------------------------------*/

/*
 * Various buffers used by the command line interpreter.
 */
static char cOutputBuffer[ data_OUTPUT_SIZE ];
static char cInputBuffer[ data_INPUT_SIZE ];

/**
 * \brief Create OS task for datastream processing
 */
void task_app_TCP_datastream_create(void)
{
    /* Create the task that handles the TCP datastream. */
    if (xTaskCreate(
            prvTCPDatastreamTask, TCP_DATASTREAM_TASK_NAME, TCP_DATASTREAM_TASK_STACK_SIZE, ( void * ) TCP_DATASTREAM_PORT, TCP_DATASTREAM_TASK_PRIORITY, &xCreatedAppTCPdatastreamTask)
        != pdPASS) {
        while (1) {
            ;
        }
    }
}

void prvTCPDatastreamTask( void *pvParameters )
{
    int32_t                     lBytes, lSent;
    struct freertos_sockaddr    xClient;
    Socket_t                    xListeningSocket, xConnectedSocket;
    socklen_t                   xSize = sizeof( xClient );
    reply_t                     reply;
    
    // Assign pointer to relevant locations in buffer for faster processing
    
    uint8_t  * inputType;
    uint8_t  * inputAddress;
    uint32_t * inputValue;

    uint8_t  * outputStatus;
    uint32_t * outputValue;
    
    // store the task number for deciding control priority later
    TCPDatastreamTaskNumber = pxGetCurrentTaskNumber();
    
    // byte [0] of input buffer is the type of packet
    inputType   = ((void *) cInputBuffer) + 0;
    // byte [1] second byte is the address
    inputAddress= ((void *) cInputBuffer) + 1;
    // bytes [2-5] are the value if needed
    inputValue  = ((void *) cInputBuffer) + 2;

    // byte [0] of ouput buffer is the type of packet
    outputStatus= ((void *) cOutputBuffer);
    // bytes [1-4] are the value returned
    outputValue = ((void *) cOutputBuffer) + 1;

    memset( cInputBuffer, 0x00, data_INPUT_SIZE );
    lSent = 0;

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

        /* Process the socket as long as it remains connected. */
        while( lSent >= 0 )
        {
            /* Receive data on the socket. */
            lBytes = FreeRTOS_recv( xConnectedSocket, cInputBuffer, data_INPUT_SIZE, 0 );

            // only process the packet if the size is correct
            if( lBytes ==  data_INPUT_SIZE)
            {
                // whats the type of the packet
                switch (*inputType)
                {
                    case READ_REGISTER:
                    {
                         *outputValue  = uGetRegister(*inputAddress, &reply);
                         *outputStatus = reply.val;
                        break;
                    }
                    case WRITE_REGISTER:
                    {
                        vSetRegister(*inputAddress, *inputValue, &reply);                       
                        *outputValue  = uGetRegister(*inputAddress, NULL);
                        *outputStatus = reply.val;
                        break;
                    }
                    case READ_PARAMETER:
                    {
                        *outputValue  = uGetParameter(*inputAddress, &reply);
                        *outputStatus = reply.val;
                        break;
                    }
                    case WRITE_PARAMETER:
                    {
                        vSetParameter(*inputAddress, *inputValue, &reply);
                        *outputValue  = uGetParameter(*inputAddress, NULL);
                        *outputStatus = reply.val;
                        break;
                    }
                    case SYS_COMMAND:
                    {
                        processSysCommand(*inputAddress, *inputValue, &reply);
                        *outputStatus = reply.val;
                        break;
                    }
                    case CONTROL_INTERFACE:
                    {
                        if (processControlInterfaceCommand())
                        {
                            *outputStatus = CONTROL_INTERFACE_OK.val;
                        }
                        else
                        {
                            *outputStatus = CONTROL_INTERFACE_ERROR.val;
                        }
                        break;
                    }
                    default:
                    {
                        *outputStatus = INPUT_TYPE_ERROR.val;
                        break;
                    }
                }
                /* Send the output as prepared above. */
                lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  data_OUTPUT_SIZE, 0 );
                
                // clear input and output buffers
                memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
            }
            // something is recieved but size is incorrect
            else if ( lBytes >= 0)
            {
                *outputStatus = PACKET_SIZE_ERROR.val;
                /* Send the output as prepared above. */
                lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  data_OUTPUT_SIZE, 0 );
                
                // clear input and output buffers
                memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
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
/*-----------------------------------------------------------*/
