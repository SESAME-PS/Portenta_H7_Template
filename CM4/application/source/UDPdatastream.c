/*
 * UDPdatastream.c
 *
 * Created: 05/04/2021 9:44:46 AM
 *  Author: Sofian
 */ 

#include "UDPdatastream.h"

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

/* FreeRTOS+UDP includes. */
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

static TaskHandle_t         xCreatedAppUDPdatastreamTask;

/*
 * The task that handles the datastream over tcp socket.
 */
static void prvUDPDatastreamTask( void *pvParameters );

/*-----------------------------------------------------------*/

/*
 * Various buffers used by the command line interpreter.
 */
static char cOutputBuffer[ data_OUTPUT_SIZE ];
static char cInputBuffer[ data_INPUT_SIZE ];

/**
 * \brief Create OS task for datastream processing
 */
void task_app_UDP_datastream_create(void)
{
    /* Create the task that handles the UDP datastream. */
    if (xTaskCreate(
            prvUDPDatastreamTask, UDP_DATASTREAM_TASK_NAME, UDP_DATASTREAM_TASK_STACK_SIZE, ( void * ) UDP_DATASTREAM_PORT, UDP_DATASTREAM_TASK_PRIORITY, &xCreatedAppUDPdatastreamTask)
        != pdPASS) {
        while (1) {
            ;
        }
    }
}

void prvUDPDatastreamTask( void *pvParameters )
{
    int32_t                     lBytes;
    struct freertos_sockaddr    xClient;
    Socket_t                    xListeningSocket;
    reply_t                     reply;
    
    // Assign pointer to relevant locations in buffer for faster processing
    
    uint8_t  * inputType;
    uint8_t  * inputAddress;
    uint32_t * inputValue;

    uint8_t  * outputStatus;
    uint32_t * outputValue;
    
    // store the task number for deciding control priority later
    UDPDatastreamTaskNumber = pxGetCurrentTaskNumber();
    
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

    /* Attempt to open the socket.  The port number is passed in the task
    parameter.  The strange casting is to remove compiler warnings on 32-bit
    machines.  */
    xListeningSocket = prvOpenUDPServerSocket( ( uint16_t ) ( ( uint32_t ) pvParameters ) & 0xffffUL );

	if( xListeningSocket != FREERTOS_INVALID_SOCKET )
    {
        for( ;; )
        {
            /* Receive data on the socket. */
            lBytes = FreeRTOS_recvfrom( xListeningSocket, cInputBuffer, data_INPUT_SIZE, 0, &xClient, 0);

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
                FreeRTOS_sendto( xListeningSocket, cOutputBuffer,  data_OUTPUT_SIZE, 0, &xClient, 0);
                
                // clear input and output buffers
                memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
            }
            // something is recieved but size is incorrect
            else if ( lBytes >= 0)
            {
                *outputStatus = PACKET_SIZE_ERROR.val;
                /* Send the output as prepared above. */
                FreeRTOS_sendto( xListeningSocket, cOutputBuffer,  data_OUTPUT_SIZE, 0, &xClient, 0);
                
                // clear input and output buffers
                memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
            }
        }
    }
    else
	{
		/* The socket could not be opened. */
		vTaskDelete( NULL );
	}
}
/*-----------------------------------------------------------*/
