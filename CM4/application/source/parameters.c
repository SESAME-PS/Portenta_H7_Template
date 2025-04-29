/*
 * flash.c
 *
 * Created: 2/7/2021 3:29:12 PM
 *  Author: Sofian.jafar
 */ 

#include "parameters.h"

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "FreeRTOS_CLI.h"
#include "FreeRTOSIPConfig.h"

/* Standard includes. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Other includes. */
#include "printf.h"
#include "application_config.h"
//#include "driver_init.h"
#include "application_commands.h"


// Parameters to be used by the system, must be 32 bits aligned to be written to Flash properly
parameters_t PARS __attribute__( ( section( ".dtcmram" ), aligned( 32 ) ) );

// parameters stored in flash, all flash storage must be aligned to the size of the chunk
parameters_t flashParameters __attribute__( ( section(".usr_flash" ) , aligned(256)));

// Union used to read and write parameters as binary
union Parameter
{
    uint32_t    ivalue;
    float       fvalue;
};

/*************************************
    Static functions prototypes
 ************************************/
/*
 * Register the commands for flash handling
 */
static void     vRegisterParameters_CLICommands( void );

static void     initialize_parameters_in_flash(void);

/*************************************
    CLI commands callback functions
 ************************************/

/*
 * Implements set parameter value as an integer.
 */
static BaseType_t  prvwrite_Parameter( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString );

/*
 * Implements read parameter value as an integer.
 */
static BaseType_t  prvread_Parameter( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString );

/*************************************
        CLI commands structures
 ************************************/
/* Structure that defines the "PAR:W:INT <LIST> <ADDRESS> <VALUE> <DataType:i,f>" command line command. */
static const   CLI_Command_Definition_t writeParameter =
{
    "PAR:W",
    "\r\nPAR:W <ADDRESS> <VALUE> <DataType:i,f>:\r\n Write Integer[i] or Float[f] into <ADDRESS>ed location in parameter <LIST>.\r\n",
    prvwrite_Parameter, /* The function to run. */
    3 /* two parameters expected. */
};

/* Structure that defines the "PAR:R <LIST> <ADDRESS> <DataType:i,f>" command line command. */
static const   CLI_Command_Definition_t readParameter =
{
    "PAR:R",
    "\r\nPAR:R <ADDRESS> <DataType:i,f> :\r\n Read Integer[i] or Float[f] from <ADDRESS>ed location in parameter <LIST>.\r\n",
    prvread_Parameter, /* The function to run. */
    2 /* one parameter expected. */
};


/*************************************
        Function definitions
 ************************************/
/*
 * change value of parameter using it's address in the struct
 */
void     vSetParameter(uint32_t address, uint32_t value, reply_t * reply)
{
    if (controllingTaskNumber == pxGetCurrentTaskNumber())
    {
        if (address < PARAMETER_COUNT)
        {
            // offset the pointer value by (address of parameter * 4 bytes(size of parameter))
            uint32_t pointer = (uint32_t) &PARS + ((address) * 4);
            memcpy((void *)(pointer), &value, 4);
            *reply = WRITE_PARAMETER_OK;
        }
        else
        {
            *reply = ADDRESS_OUT_OF_RANGE_ERROR;
        }
    }
    else
    {
        *reply = CONTROL_INTERFACE_ERROR;
    }
}

/*
 * get value of parameter using it's address in the struct
 */
uint32_t uGetParameter(uint32_t address, reply_t * reply)
{
    if (address < PARAMETER_COUNT)
    {
        // offset the pointer value by (address of parameter * 4 bytes(size of parameter))
        uint32_t pointer = (uint32_t) &PARS + ((address) * 4);
        *reply = READ_PARAMETER_OK;
        return *(uint32_t *)(pointer);
    }
    else
    {
        *reply = ADDRESS_OUT_OF_RANGE_ERROR;
        return 0;
    }
}

/*
 * write parameters struct to flash
 */
void vWritetoFlash(void)
{
    // parameters_t emptyPars __attribute__((aligned(32)));
    HAL_FLASH_Unlock();

    // First must erase the flash sector in order to write to it
    FLASH_Erase_Sector(FLASH_SECTOR_7, FLASH_BANK_1, VOLTAGE_RANGE_2);

    // flash is programmed in chunks at a time so program it accordingly
    for (uint16_t i = 0; i < PARAMETER_COUNT; i++) // TODO: Fix this, last parameters will not be used if they are less than 8.
    {
        if (i % ( FLASH_PARS_PER_CHUNK ) == 0)
        {
            // HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, ((uint32_t) &flashParameters) + sizeof(uint32_t) * i, ((uint32_t)&emptyPars) + sizeof(uint32_t) * i);
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, ((uint32_t) &flashParameters) + sizeof(uint32_t) * i, ((uint32_t)&PARS) + sizeof(uint32_t) * i);
        }
    }
    
//    HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, ((uint32_t) &flashParameters), ((uint32_t) &PARS));

    HAL_FLASH_Lock();
}

/*
 * read parameters struct from flash
 */
void vReadFromFlash(void)
{
    PARS = flashParameters;
}

static BaseType_t prvwrite_Parameter( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
    char            *pcAddress, *pcValue, *pcDataType;
    BaseType_t      xParameterStringLength;
    uint32_t        address;
    union Parameter par; 
    reply_t         reply;

    /* Obtain the data type for value to be written in that address. 
    Getting last parameter because text needs to be nulled at the end*/
    pcDataType = ( char * ) FreeRTOS_CLIGetParameter
                                    (
                                        pcCommandString,  /* The command string itself. */
                                        3,      /* Return the second parameter. */
                                        &xParameterStringLength /* Store the parameter string length. */
                                    );

    /* Sanity check something was returned. */
    configASSERT( pcDataType );
    
    /* this should be either i or f, give error if anything else. */
    if ( xParameterStringLength != 1)
    {
        strcat( pcWriteBuffer, SYNTAX_ERROR.string);
        return pdFALSE;
    }
    
    /* Obtain the value to be written in that address. 
    Getting value first because text needs to be nulled at the end*/
    pcValue = ( char * ) FreeRTOS_CLIGetParameter
                                    (
                                        pcCommandString,  /* The command string itself. */
                                        2,      /* Return the second parameter. */
                                        &xParameterStringLength /* Store the parameter string length. */
                                    );

    /* Sanity check something was returned. */
    configASSERT( pcValue );
    /* Terminate the string. */
    pcValue[ xParameterStringLength ] = 0x00;
    
    if (pcDataType[0] == 'i')
    {
        par.ivalue = strtoul(pcValue, NULL, 0);
    }
    else if (pcDataType[0] == 'f')
    {
        par.fvalue = strtof(pcValue, NULL);
    }
    else
    {
        strcat( pcWriteBuffer, SYNTAX_ERROR.string);
        return pdFALSE;
    }
    
    /* Obtain the address of the parameter. */
    pcAddress = ( char * ) FreeRTOS_CLIGetParameter
                                (
                                    pcCommandString,  /* The command string itself. */
                                    1,      /* Return the first parameter. */
                                    &xParameterStringLength /* Store the parameter string length. */
                                );

    /* Sanity check something was returned. */
    configASSERT( pcAddress );
    /* Terminate the string. */
    pcAddress[ xParameterStringLength ] = 0x00;
    address = strtoul(pcAddress, NULL, 0);

    vSetParameter(address, par.ivalue, &reply);
    
    strcat( pcWriteBuffer, reply.string);

    return pdFALSE;
}

static BaseType_t  prvread_Parameter( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
    char            *pcAddress, *pcDataType;
    BaseType_t      xParameterStringLength;
    uint32_t        address;
    union Parameter par;
    reply_t    reply;

    /* Obtain the data type for value to be written in that address. 
    Getting last parameter because text needs to be nulled at the end*/
    pcDataType = ( char * ) FreeRTOS_CLIGetParameter
                                    (
                                        pcCommandString,  /* The command string itself. */
                                        2,      /* Return the second parameter. */
                                        &xParameterStringLength /* Store the parameter string length. */
                                    );

    /* Sanity check something was returned. */
    configASSERT( pcDataType );
    
    /* this should be either i or f, give error if anything else. */
    if ( xParameterStringLength != 1)
    {
        strcat( pcWriteBuffer, SYNTAX_ERROR.string);
        return pdFALSE;
    }

    /* Obtain the address of the parameter. */
    pcAddress = ( char * ) FreeRTOS_CLIGetParameter
                                (
                                    pcCommandString,  /* The command string itself. */
                                    1,      /* Return the first parameter. */
                                    &xParameterStringLength /* Store the parameter string length. */
                                );

    /* Sanity check something was returned. */
    configASSERT( pcAddress );
    /* Terminate the string. */
    pcAddress[ xParameterStringLength ] = 0x00;
    address = strtoul(pcAddress, NULL, 0);

    par.ivalue = uGetParameter(address, &reply);

    if (reply.val == READ_PARAMETER_OK.val)
    {
        if (pcDataType[0] == 'i')
        {
            sprintf(pcWriteBuffer, "%u\r\n", par.ivalue);
        }
        else if (pcDataType[0] == 'f')
        {
            sprintf(pcWriteBuffer, "%e\r\n", par.fvalue);
        }
        else
        {
            strcat( pcWriteBuffer, SYNTAX_ERROR.string);
        }
    }
    else
    {
        strcat( pcWriteBuffer, reply.string);
    }

    return pdFALSE;
}

void vRegisterParameters_CLICommands( void )
{
    /* Register all the command line commands defined immediately above. */
    FreeRTOS_CLIRegisterCommand( &writeParameter );
    FreeRTOS_CLIRegisterCommand( &readParameter );
}

void init_Parameters(void)
{
    initialize_parameters_in_flash();
    
    // read stored parameters to be used
    // TODO: check if flash is empty, if so initialize it with default values
    // TODO: reenabele this after writing to flash is enabled
    // vReadFromFlash();

    // register all commands for parameter handling
    vRegisterParameters_CLICommands();
}

void initialize_parameters_in_flash()
{
    PARS.I_PS_PS_MAX                       = 15;
    PARS.V_PS_PS_MAX                       = 20;
    PARS.I_PS_MAX                          = 8;
    PARS.I_PS_MIN                          = 0;
    PARS.I_PS_SETPOINT                     = 0;
    PARS.V_PS_MAX                          = 6;
    PARS.V_PS_MIN                          = 0;
    PARS.V_PS_SETPOINT                     = 5.5;

    PARS.I_GUN_PER_V                        = -1;

    PARS.TRIG_PERIOD                        = 1;
    PARS.I_GUN_TRIG_REFERENCE               = 0.8f;
    PARS.DI_DT_MAX                          = 0.0125f;
    
    PARS.I_GUN_TRIG_REFERENCE_MAX           = 1.2f;

    PARS.KP_STANDBY                         = 200;
    PARS.KI_STANDBY                         = 700;
    PARS.KD_STANDBY                         = 0;

    PARS.KP_TRIG                            = 0.005f;
    PARS.KI_TRIG                            = 0.25f;
    PARS.KD_TRIG                            = 0;

    PARS.I_PS_INTERLOCK_VAL                = 8.5f;
    PARS.V_PS_INTERLOCK_VAL                = 6.0f;
    PARS.I_GUN_INTERLOCK_VAL                = 300.0f;
    PARS.I_GUN_SPARK_INTERLOCK_VAL          = 2.5f;
    PARS.I_GUN_SPARK_INTERLOCK_COUNT        = 3;            
    PARS.RESISTANCE_HIGH_INTERLOCK_VAL  = 5;
    PARS.RESISTANCE_LOW_INTERLOCK_VAL   = 0.1f;
    PARS.STANDBY_EMISSION_INTERLOCK_VAL     = 8;            
    PARS.TRIGON_EMISSION_INTERLOCK_VAL      = 8.5;            
    PARS.INTERLOCKS_MASK                    = 0xFFFFFFFF;
    
    unset_bit(PARS.INTERLOCKS_MASK, RESISTANCE_INTERLOCK_BIT);

    PARS.STANDBY_TRIGGER_WARNING_TIME       = 3;
    PARS.TRIGGER_TIMEOUT_WARNING_TIME       = 2;
    
    PARS.I_PS_ADC_CH                       = 0;
    PARS.V_PS_ADC_CH                       = 1;
    PARS.I_GUN_ADC_CH                       = 4;
    PARS.DAC1_FB_ADC_CH                     = 6;
    PARS.DAC2_FB_ADC_CH                     = 7;
    PARS.DAC3_FB_ADC_CH                     = 8;
    PARS.DAC4_FB_ADC_CH                     = 9;

    PARS.ADC_AVERAGE_SAMPLES                = 20;

    for (uint32_t i = 0; i < (sizeof(PARS.ADC_OFFSET) / 4); i++ )
    {
        PARS.ADC_OFFSET[i] = 0;
        PARS.ADC_GAIN[i] = 1;
    }
    
    PARS.I_PS_DAC_CH                       = 0;
    PARS.V_PS_DAC_CH                       = 1;

    PARS.USES_DHCP                          = 0;
    
    PARS.IP_ADDR[0]                         = configIP_ADDR0;
    PARS.IP_ADDR[1]                         = configIP_ADDR1;
    PARS.IP_ADDR[2]                         = configIP_ADDR2;
    PARS.IP_ADDR[3]                         = configIP_ADDR3;

    PARS.GATEWAY_ADDR[0]                    = configGATEWAY_ADDR0;
    PARS.GATEWAY_ADDR[1]                    = configGATEWAY_ADDR1;
    PARS.GATEWAY_ADDR[2]                    = configGATEWAY_ADDR2;
    PARS.GATEWAY_ADDR[3]                    = configGATEWAY_ADDR3;

    PARS.DNS_SERVER_ADDR[0]                 = configDNS_SERVER_ADDR0;
    PARS.DNS_SERVER_ADDR[1]                 = configDNS_SERVER_ADDR1;
    PARS.DNS_SERVER_ADDR[2]                 = configDNS_SERVER_ADDR2;
    PARS.DNS_SERVER_ADDR[3]                 = configDNS_SERVER_ADDR3;

    PARS.NET_MASK[0]                        = configNET_MASK0;
    PARS.NET_MASK[1]                        = configNET_MASK1;
    PARS.NET_MASK[2]                        = configNET_MASK2;
    PARS.NET_MASK[3]                        = configNET_MASK3;

    PARS.FILTER_COEFFS[0]                   = 1;
    PARS.FILTER_COEFFS[1]                   = 0;
    PARS.FILTER_COEFFS[2]                   = 0;
    PARS.FILTER_COEFFS[3]                   = 0;
    PARS.FILTER_COEFFS[4]                   = 0;

    // TODO: enable writing to flash later
    // vWritetoFlash();
}
