/*
 * firmware.c
 *
 * Created: 09/29/2022 3:07:59 PM
 * Author: Sofian
 */ 

#include "firmware.h"

/* Standard includes. */
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

#include <errno.h>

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
#define data_INPUT_SIZE	    FLASH_BYTES_PER_CHUNK

/* Dimensions the buffer into which putput packet is placed. [bytes] */
#define data_OUTPUT_SIZE	128

/* DEL acts as a backspace. */
#define cmdASCII_DEL		( 0x7F )

static TaskHandle_t         xCreatedAppFirmwareTask;

static FLASH_EraseInitTypeDef   firmwareFlash;

/*
 * The task that handles the datastream over tcp socket.
 */
static void prvFimwareTask( void *pvParameters );

/*-----------------------------------------------------------*/

/*
 * Various buffers used by the command line interpreter.
 */
static char cInputBuffer[ data_INPUT_SIZE ] __attribute__( (aligned( 32 ) ) );
static char cOutputBuffer[ data_OUTPUT_SIZE ];

/**
 * \brief Create OS task for firmware update
 */
void task_app_firmware_create(void)
{
    /* Create the task that handles the firmware download over TCP socket. */
    if (xTaskCreate(
            prvFimwareTask, FIRMWARE_DL_TASK_NAME, FIRMWARE_DL_TASK_STACK_SIZE, ( void * ) FIRMWARE_DL_PORT, FIRMWARE_DL_TASK_PRIORITY, &xCreatedAppFirmwareTask)
        != pdPASS) {
        while (1) {
            ;
        }
    }
}

void prvFimwareTask( void *pvParameters )
{
	BaseType_t                  lBytes, lSent;
    struct freertos_sockaddr    xClient;
    Socket_t                    xListeningSocket, xConnectedSocket;
    TickType_t                  xReceiveTimeOut = pdMS_TO_TICKS(FIRMWARE_DL_TIMEOUT);
    socklen_t                   xSize = sizeof( xClient );
    
    bool                        downloadEnable            = false;
    uint32_t                    flashOffset               = 0;
    uint32_t                    newFirmwareSize           = 0;
    uint32_t                    newFirmwareRemainingBytes = 0;
    
    // configuration struct for erasing flash only on firmware sectors
    firmwareFlash.TypeErase     = FLASH_TYPEERASE_SECTORS;
    firmwareFlash.Banks         = FLASH_BANK_2; // always erase bank 2
    firmwareFlash.Sector        = FLASH_SECTOR_0;   // start erasing at sector 0
    firmwareFlash.NbSectors     = 7;    // erase 7 sectors
    firmwareFlash.VoltageRange  = VOLTAGE_RANGE_2;

    // reset input/output buffers
    memset( cInputBuffer, 0x00, data_INPUT_SIZE );
    memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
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

            // sprintf(cOutputBuffer, "bytes received %ld.\n", lBytes);
            // lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );

            // data is received, proccess it
            if (lBytes > 0)
            {   
                // Something is received in download mode
                if ( downloadEnable )
                {
                    // add offset for next write command
                    flashOffset += (uint32_t)lBytes;
                    
                    // if size of file is corrects
                    if ( flashOffset <= newFirmwareSize )
                    {
                        // only write data to flash if received data is 32 bytes, or less than 32 bytes and equal to the remaining bytes
                        if ( ( lBytes == FLASH_BYTES_PER_CHUNK ) || ( lBytes == newFirmwareRemainingBytes ))
                        {
                            // HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, 0x08100000 + flashOffset, cInputBuffer);
                            
                            // count remaining bytes
                            newFirmwareRemainingBytes -= (uint32_t)lBytes;
                            
                            sprintf(cOutputBuffer, "Remaining bytes: %ld.\n", newFirmwareRemainingBytes);
                            /* Send the output as prepared above. */
                            lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );

                            if ( newFirmwareRemainingBytes == 0 )
                            {
                                // firmware download finished
                                downloadEnable  = false;
                            
                                /* Set the receive timeout. */
                                xReceiveTimeOut = portMAX_DELAY;
                                FreeRTOS_setsockopt( xListeningSocket,            /* The socket being modified. */
                                                     0,                   /* Not used. */
                                                     FREERTOS_SO_RCVTIMEO,/* Setting receive timeout. */
                                                     &xReceiveTimeOut, /* Thes timeout value. */
                                                     sizeof(xReceiveTimeOut) );                 /* Not used. */
                            }
                        }

                    }
                    else
                    {
                        strcpy(cOutputBuffer, "File exceeds expected size, firmware download did not succeed, do not switch firmware banks.\n");
                        
                        /* Send the output as prepared above. */
                        lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );
                    }
                    
                    // clear input and output buffers
                    memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                    memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
                }
                // something is recieved not in download mode
                else
                {
                    if ( cInputBuffer[0] == 'D' )
                    {
                        newFirmwareSize = strtoul(&cInputBuffer[2], NULL, 0);

                        // Check if number of bytes is correct and acceptable                    
                        if ( newFirmwareSize < 10 || newFirmwareSize > FIRMWARE_MAX_SIZE || errno != 0 )
                        {
                            sprintf(cOutputBuffer, "Invalid size. Specify size of the firmware in bytes. Maximum allowed is %ld bytes.\n", FIRMWARE_MAX_SIZE);
                            lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );
                        }
                        else
                        {
                            // First must erase the flash sector in order to write to it
                            // sprintf(cOutputBuffer, "Preparing Flash to receive %ld bytes.\n", newFirmwareSize);
                            // lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );

                            // Download should be prepared now
                            HAL_FLASH_Unlock();

                            // First must erase the flash sector in order to write to it
                            strcpy(cOutputBuffer, "Erasing flash, please wait.\n");
                            lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );
                            // HAL_FLASHEx_Erase(&firmwareFlash, &flashEraseError);
                            
                            newFirmwareRemainingBytes = newFirmwareSize;
                            flashOffset     = 0;
                            downloadEnable  = true;
                            
                            /* Set the receive timeout. */
                            xReceiveTimeOut = pdMS_TO_TICKS(FIRMWARE_DL_TIMEOUT);
                            FreeRTOS_setsockopt( xListeningSocket,            /* The socket being modified. */
                                                 0,                   /* Not used. */
                                                 FREERTOS_SO_RCVTIMEO,/* Setting receive timeout. */
                                                 &xReceiveTimeOut, /* Thes timeout value. */
                                                 sizeof(xReceiveTimeOut) );                 /* Not used. */

                            vTaskDelay(pdMS_TO_TICKS(100));
                            strcpy(cOutputBuffer, "Flash erased. Firmware Download Enabled. Send firmware 32 bytes at a time.\n");
                            lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );
                        }
                    }
                    else
                    {
                        strcpy(cOutputBuffer, "Unrecognized command. send 'D ####' and wait for flash to be erased then send firmware data.\n");
                        lSent = FreeRTOS_send( xConnectedSocket, cOutputBuffer,  strlen(cOutputBuffer), 0 );
                    }
                    
                    // clear input and output buffers
                    memset( cInputBuffer, 0x00, data_INPUT_SIZE );
                    memset( cOutputBuffer, 0x00, data_OUTPUT_SIZE );
                }
            }
            else if (lBytes == 0)
            {
                // Timeout occured, process it
                downloadEnable  = false;
            
                /* Set the receive timeout. */
                xReceiveTimeOut = portMAX_DELAY;
                FreeRTOS_setsockopt( xListeningSocket,            /* The socket being modified. */
                                        0,                   /* Not used. */
                                        FREERTOS_SO_RCVTIMEO,/* Setting receive timeout. */
                                        &xReceiveTimeOut, /* Thes timeout value. */
                                        sizeof(xReceiveTimeOut) );                 /* Not used. */
                strcpy(cOutputBuffer, "TimeOut");
                lSent = FreeRTOS_send(xConnectedSocket, cOutputBuffer, strlen(cOutputBuffer), 0);
            }
            else
            {
                // strcpy(cOutputBuffer, "TimeOut");
                // lSent = FreeRTOS_send(xConnectedSocket, cOutputBuffer, strlen(cOutputBuffer), 0);
                /* Socket closed? */
                break;
            }
        }

        /* Close the socket correctly. */
        prvGracefulShutdown( xListeningSocket );
    }
}
/*-----------------------------------------------------------*/
