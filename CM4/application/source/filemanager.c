/*
 * filemanager.c
 *
 *  Created on: May 9, 2024
 *      Author: Sofian
 */

#include "filemanager.h"


/* Standard includes. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

#include "application_config.h"
#include "parameters.h"
#include "registers.h"
#include "supervisor.h"
#include "taskstats.h"
#include "main.h"

#include "printf.h"

#include "stdbool.h"

#include "fatfs.h"

/*************************************
    CLI commands callback functions
 ************************************/
/*
 * list SD card files.
 */
static BaseType_t prvListFilesCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString );

/*
 * cat file contents.
 */
static BaseType_t prvCatFileCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString );

/*
 * write file contents.
 */
static BaseType_t prvWriteFileCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString );

/*************************************
        CLI commands structures
 ************************************/
/* Structure that defines the "ls" command line command. */
static const CLI_Command_Definition_t ListFiles =
{
    "ls",
    "\r\nls <path>:\r\n List file in a directory inside SD card.\r\n",
    prvListFilesCommand, /* The function to run. */
    1 /* Path parameter is expected. */
};

/* Structure that defines the "cat" command line command. */
static const CLI_Command_Definition_t CatFile =
{
    "cat",
    "\r\ncat <file>:\r\n Print the first 1000 characters of a file inside SD card.\r\n",
    prvCatFileCommand, /* The function to run. */
    1 /* Path parameter is expected. */
};

/* Structure that defines the "write" command line command. */
static const CLI_Command_Definition_t WriteFile =
{
    "write",
    "\r\nwrite <file>:\r\n Create a new <file> and write 'I LOVE YOU!' into it.\r\n",
    prvWriteFileCommand, /* The function to run. */
    1 /* Path and contents parameters are expected. */
};

void vRegisterFileManagerCLICommands( void )
{
    /* Register all the command line commands defined immediately above. */
    FreeRTOS_CLIRegisterCommand( &ListFiles );
    FreeRTOS_CLIRegisterCommand( &CatFile );
    FreeRTOS_CLIRegisterCommand( &WriteFile );
}
/*-----------------------------------------------------------*/

static void read_rc(FRESULT rc, char *error)
{
	const char *str =
		"OK\0" "DISK_ERR\0" "INT_ERR\0" "NOT_READY\0" "NO_FILE\0" "NO_PATH\0"
		"INVALID_NAME\0" "DENIED\0" "EXIST\0" "INVALID_OBJECT\0" "WRITE_PROTECTED\0"
		"INVALID_DRIVE\0" "NOT_ENABLED\0" "NO_FILE_SYSTEM\0" "MKFS_ABORTED\0" "TIMEOUT\0"
		"LOCKED\0" "NOT_ENOUGH_CORE\0" "TOO_MANY_OPEN_FILES\0" "INVALID_PARAMETER\0";
	FRESULT i;

	for (i = 0; i != rc && *str; i++) {
		while (*str++) ;
	}
	strcpy(error, str);
}

// The function for listing SD card files
static BaseType_t prvListFilesCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{    
    /* Remove compile time warnings about unused parameters, and check the
    write buffer is not NULL.  NOTE - for simplicity, this example assumes the
    write buffer length is adequate, so does not check for buffer overflows. */
    ( void ) xWriteBufferLen;
    configASSERT( pcWriteBuffer );

    static char     *pcPath;
    BaseType_t      xParameterStringLength;
	FATFS           *fs;
    static DIR      dir;    // Static directory object to keep the directory open between calls
    FILINFO         Finfo;
    BYTE            res;
    DWORD           dw;
    static QWORD    acc_size;
    static UINT     acc_files, acc_dirs;
    char            errortext[30];
    static uint32_t newRun = 1;

    if (newRun == 1)
    {
        // Obtain the directory.
        pcPath = ( char * ) FreeRTOS_CLIGetParameter
                                        (
                                            pcCommandString,  /* The command string itself. */
                                            1,      /* Return the second parameter. */
                                            &xParameterStringLength /* Store the parameter string length. */
                                        );
        if( pcPath == NULL )
        {
            /* The value was not specified, so default it root path. */
            pcPath = "";
        }

        // Open the root directory for the first time
        res = f_opendir(&dir, pcPath);
        if (res) 
        {
            read_rc(res, errortext);
            sprintf(pcWriteBuffer, "Folder Open Error: %d, %s.\n\r", res, errortext);
            pcWriteBuffer += strlen(pcWriteBuffer);
            return pdFALSE;
        }
        newRun = 0;
    
        acc_size = acc_dirs = acc_files = 0;
        
        strcpy(pcWriteBuffer, "Attrib |    Date    | Time  |   Size    | Name\n\r");
        pcWriteBuffer += strlen( pcWriteBuffer );

        // Print the header for the file list, and return to continue listing files
        return pdTRUE;
    }
    
    // header for the list is printed, now we can read the files
    res = f_readdir(&dir, &Finfo);
    if ((res == FR_OK) && Finfo.fname[0]) // if reading is successful and the file name is not empty
    {    
        if (Finfo.fattrib & AM_DIR) {
            acc_dirs++;
        } else {
            acc_files++; acc_size += Finfo.fsize;
        }
        sprintf(pcWriteBuffer, "%c%c%c%c%c    %u/%02u/%02u   %02u:%02u   %9lu   %s\n\r",
                (Finfo.fattrib & AM_DIR) ? 'D' : '-',
                (Finfo.fattrib & AM_RDO) ? 'R' : '-',
                (Finfo.fattrib & AM_HID) ? 'H' : '-',
                (Finfo.fattrib & AM_SYS) ? 'S' : '-',
                (Finfo.fattrib & AM_ARC) ? 'A' : '-',
                (Finfo.fdate >> 9) + 1980, (Finfo.fdate >> 5) & 15, Finfo.fdate & 31,
                (Finfo.ftime >> 11), (Finfo.ftime >> 5) & 63,
                Finfo.fsize, Finfo.fname);
        pcWriteBuffer += strlen( pcWriteBuffer );
        // return to continue listing files
        return pdTRUE;
    }

    // listing is done, close the directory and print the summary
    sprintf(pcWriteBuffer, "%4u File(s),%12llu bytes total\n\r%4u Dir(s)", acc_files, acc_size, acc_dirs);
    pcWriteBuffer += strlen( pcWriteBuffer );

    res = f_getfree(pcPath, &dw, &fs);
    if (res == FR_OK) {
        sprintf(pcWriteBuffer, ", %12llu bytes free\n\r", (QWORD)dw * fs->csize * 512);
        pcWriteBuffer += strlen( pcWriteBuffer );
    } 
    else
    {
        read_rc(res, errortext);
        sprintf(pcWriteBuffer, "Get Free Size Error: %d %s\r\n", res, errortext);
        pcWriteBuffer += strlen(pcWriteBuffer);
    }
    
    res = f_closedir(&dir);
    if (res) 
    {
        read_rc(res, errortext);
        sprintf(pcWriteBuffer, "Folder Close Error: %d %s\r\n", res, errortext);
        pcWriteBuffer += strlen(pcWriteBuffer);
    }

    // reset the newRun variable for the next call
    newRun = 1;

    return pdFALSE;
}

// The function for printing the first 1000 characters of a file in the SD card
static BaseType_t prvCatFileCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{    
    /* Remove compile time warnings about unused parameters, and check the
    write buffer is not NULL.  NOTE - for simplicity, this example assumes the
    write buffer length is adequate, so does not check for buffer overflows. */
    ( void ) xWriteBufferLen;
    configASSERT( pcWriteBuffer );

    char            *pcPath;
    BaseType_t      xParameterStringLength;
    UINT        readcount = 0;
    FIL             file;				/* File object */
    BYTE            res;
    char            errortext[30];

    // Obtain the directory.
    pcPath = ( char * ) FreeRTOS_CLIGetParameter
                                    (
                                        pcCommandString,  /* The command string itself. */
                                        1,      /* Return the second parameter. */
                                        &xParameterStringLength /* Store the parameter string length. */
                                    );
    if( pcPath == NULL )
    {
        /* The value was not specified, print an error. */
        strcat(pcWriteBuffer, "No path provided.\n\r");
        return pdFALSE;
    }    

    res = f_open(&file, pcPath, FA_READ);
    if (res) 
    {
        read_rc(res, errortext);
        sprintf(pcWriteBuffer, "File Open Error: %d, %s.\n\r", res, errortext);
        pcWriteBuffer += strlen(pcWriteBuffer);
    }
    else
    {
        // read the first 1000 characters from the file.
        res = f_read(&file, pcWriteBuffer, 1000, &readcount);
        if (res) 
        {
            read_rc(res, errortext);
            sprintf(pcWriteBuffer, "File Read Error: %d, %s.\n\r", res, errortext);
            pcWriteBuffer += strlen(pcWriteBuffer);
        }

        // close the file after reading it
        res = f_close(&file);
        if (res) 
        {
            read_rc(res, errortext);
            sprintf(pcWriteBuffer, "File Close Error: %d, %s.\n\r", res, errortext);
            pcWriteBuffer += strlen(pcWriteBuffer);
            return pdFALSE;
        }

        // Add new line and carriage return after the file is read.
        pcWriteBuffer[readcount] = 0x00;
        strcat(&pcWriteBuffer[readcount], "\n\r");
    }

	return pdFALSE;
}

// The function for writing new file to the SD card
static BaseType_t prvWriteFileCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{    
    /* Remove compile time warnings about unused parameters, and check the
    write buffer is not NULL.  NOTE - for simplicity, this example assumes the
    write buffer length is adequate, so does not check for buffer overflows. */
    ( void ) xWriteBufferLen;
    configASSERT( pcWriteBuffer );

    char            *pcPath;
    char            sampleText[20] = "I LOVE YOU!\r\n";
    BaseType_t      xParameterStringLength;
    FIL             file;				/* File object */
    BYTE            res;
    char            errortext[30];
    uint32_t	byteswritten;

    // Obtain the file name.
    pcPath = ( char * ) FreeRTOS_CLIGetParameter
                                    (
                                        pcCommandString,  /* The command string itself. */
                                        1,      /* Return the second parameter. */
                                        &xParameterStringLength /* Store the parameter string length. */
                                    );
    if( pcPath == NULL )
    {
        /* The value was not specified, print an error. */
        strcat(pcWriteBuffer, "No path provided.\n\r");
        return pdFALSE;
    }    
    
    res = f_open(&file, pcPath, FA_CREATE_ALWAYS | FA_WRITE);
    if (res) 
    {
        read_rc(res, errortext);
        sprintf(pcWriteBuffer, "File Open Error: %d, %s.\n\r", res, errortext);
        pcWriteBuffer += strlen(pcWriteBuffer);
    }
    else
    {
        // Write file to SD card              
        res = f_write(&file, sampleText, strlen(sampleText), (void *)&byteswritten);
        if (res) 
        {
            read_rc(res, errortext);
            sprintf(pcWriteBuffer, "File Write Error: %d, %s.\n\r", res, errortext);
            pcWriteBuffer += strlen(pcWriteBuffer);
        }
        else if (byteswritten == 0)
        {
            strcat(pcWriteBuffer, "Error! No bytes written to file!");
        }
        else
        {
            strcat(pcWriteBuffer, "File write complete!\n\r");
        }

        // close the file after writing to it
        res = f_close(&file);
        if (res) 
        {
            read_rc(res, errortext);
            sprintf(pcWriteBuffer, "File Close Error: %d, %s.\r\n", res, errortext);
            pcWriteBuffer += strlen(pcWriteBuffer);
            return pdFALSE;
        }
    }
	return pdFALSE;
}
