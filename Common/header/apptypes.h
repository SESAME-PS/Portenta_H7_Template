/*
 * types.h
 *
 * Created: 3/16/2021 3:53:46 PM
 *  Author: Sofian
 */ 


#ifndef TYPES_H_
#define TYPES_H_

#include <stdint.h>

/****************** TCP Datastream *******************/
enum datastream_inputType
{
    SYS_COMMAND         = 0,
    READ_REGISTER       = 1,
    WRITE_REGISTER      = 2,
    READ_PARAMETER      = 3,
    WRITE_PARAMETER     = 4,
    CONTROL_INTERFACE   = 5
};

/* Replies and their meanings
   These are defined in main() */
typedef struct
{
    uint8_t val;
    char    string[19];
}reply_t;

// define errors codes and their corresponding strings
#define SYS_COMMAND_OK_REPLY_VAL                0
#define SYS_COMMAND_OK_REPLY_STRING             "OK\r\n\0"
#define READ_REGISTER_OK_REPLY_VAL              1
#define READ_REGISTER_OK_REPLY_STRING           "OK\r\n\0"
#define WRITE_REGISTER_OK_REPLY_VAL             2
#define WRITE_REGISTER_OK_REPLY_STRING          "OK\r\n\0"
#define READ_PARAMETER_OK_REPLY_VAL             3
#define READ_PARAMETER_OK_REPLY_STRING          "OK\r\n\0"
#define WRITE_PARAMETER_OK_REPLY_VAL            4
#define WRITE_PARAMETER_OK_REPLY_STRING         "OK\r\n\0"
#define CONTROL_INTERFACE_OK_REPLY_VAL          5
#define CONTROL_INTERFACE_OK_REPLY_STRING       "OK\r\n\0"
#define SYS_COMMAND_ERROR_REPLY_VAL             6
#define SYS_COMMAND_ERROR_REPLY_STRING          "Command error\r\n\0"
#define INPUT_TYPE_ERROR_REPLY_VAL              7
#define INPUT_TYPE_ERROR_REPLY_STRING           ""
#define PACKET_SIZE_ERROR_REPLY_VAL             8
#define PACKET_SIZE_ERROR_REPLY_STRING          ""
#define ADDRESS_OUT_OF_RANGE_ERROR_REPLY_VAL    9
#define ADDRESS_OUT_OF_RANGE_ERROR_REPLY_STRING "Address error\r\n\0"
#define PERMISSION_ERROR_REPLY_VAL              10
#define PERMISSION_ERROR_REPLY_STRING           "Read-only error\r\n\0"
#define CONTROL_INTERFACE_ERROR_REPLY_VAL       11
#define CONTROL_INTERFACE_ERROR_REPLY_STRING    "Not in Control\r\n\0"
#define SYNTAX_ERROR_REPLY_VAL                  12
#define SYNTAX_ERROR_REPLY_STRING               "Syntax Error\r\n\0"
#define PARAMETERS_ERROR_REPLY_VAL              13
#define PARAMETERS_ERROR_REPLSTRING             "Parameters Error\r\n\0"

/****************** CONTROL *******************/
typedef enum
{
    command_OFF                 =   1   ,
    command_STANDBY             =   2   ,
    command_TRIGON              =   3   ,
    command_INTERLOCK           =   4   ,
    command_RESET               =   5   ,
    command_START_LOGGER        =   6   ,
    command_STOP_LOGGER         =   7   ,
    command_READ_FLASH          =   8   ,
    command_WRITE_FLASH         =   9   ,
    command_CALIBRATE_ADC       =   10  ,
    command_COPY_CALIBRATION    =   11  ,
    command_CONTROL_REMOTE      =   12  ,
    command_CONTROL_LOCAL       =   13  ,
    command_OSCILLOSCOPE_ENABLE =   14  ,
    command_OSCILLOSCOPE_ARM    =   15  ,
    command_OSCILLOSCOPE_STOP   =   16  ,
    command_OSCILLOSCOPE_DISABLE=   17  ,
    command_RESET_FIRMWARE      =   255
}sys_command_t;

typedef enum
{
    control_UNDECIDED       = 0,
    control_TCP_CLI         = 1,
    control_TCP_DATASTREAM  = 2,
    control_UDP_DATASTREAM  = 3,
    control_USB             = 4
}control_interface_t;

/****************** MACHINE *******************/
// Messages that can be sent to the task using the notifications
typedef enum
{
    machine_message_STANDBY     ,   // set PS ON
    machine_message_TRIGON      ,   // set PS ON
    machine_message_OFF         ,   // set PS OFF
    machine_message_REMOTE      ,   // set PS in remote mode
    machine_message_LOCAL       ,   // set PS in local mode
    machine_message_INTERLOCK   ,   // set PS to Interlock state
    machine_message_RESET       ,   // reset the state to off
    machine_message_POLL            // poll inputs to check PS status
} machine_message_t;
// message size
#define xmachine_message_SIZE   ( sizeof(machine_Command_t) )

// state of task
typedef enum
{
    machine_state_OFF               ,   // power supply is off
    machine_state_RAMPINGUP         ,   // AGPS is transitioning from OFF to STANDBY and has not reached desired AG Current
    machine_state_RAMPINGDN         ,   // AGPS is transitioning to OFF and has not reached desired AG Current
    machine_state_STANDBY           ,   // Power Supply is in STANDBY mode
    machine_state_TRIGON            ,   // AGPS has transitioned from STANDBY to TRIGON by recieving the trig on command
    machine_state_RESET             ,   // a transient state between states
    machine_state_LOCAL             ,   // AGPS power supplies are being controller locally
    machine_state_TIMEOUT   = 10    ,   // time-out event after state transition, it means one of the power supplies is not responding
    machine_state_INTERLOCK = 20    ,   // AGPS interlocked
    machine_state_UNDEFINED = 999   ,   // for catching things that should not happen
    
    machine_state_dummy     = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} machine_state_t;

// state of control (remote / local)
typedef enum
{
    control_mode_REMOTE = 0,   
    control_mode_LOCAL  = 1,
    control_mode_dummy  = 0xFFFFFFFF        
} control_mode_t;

/****************** REGULATOR *******************/
// Messages that can be sent to the task using the notifications
typedef enum
{
    regulator_message_STANDBY   ,   // set PS ON
    regulator_message_TRIGON    ,   // set PS ON
    regulator_message_OFF       ,   // set PS OFF
    regulator_message_INTERLOCK ,   // set PS to Interlock state
    regulator_message_RESET     ,   // reset the state to off
    regulator_message_POLL      ,   // trigger the regulator using the RTOS timer (STANDBY mode)
    regulator_message_TRIG          // trigger the regulator using the exyetnal timing trigger (TRIGON mode)
} regulator_message_t;
// message size
#define xregulator_message_SIZE   ( sizeof(regulator_Command_t) )

// state of task
typedef enum
{
    regulator_state_OFF             ,   // HV off
    regulator_state_RAMPINGUP       ,   // AGPS is transitioning from OFF to STANDBY and has not reached desired AG Current
    regulator_state_RAMPINGDN       ,   // AGPS is transitioning to OFF and has not reached desired AG Current
    regulator_state_STANDBY         ,   // AGPS is in STANDBY mode (HV ON and Filament ON)
    regulator_state_TRIGON          ,   // AGPS has transitioned from STANDBY to TRIGON by recieving the trig on command
    regulator_state_UNDEFINED = 999 ,  // for catching things that should not happen

    regulator_state_dummy     = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} regulator_state_t;

/****************** SUPERVISOR *******************/
// Messages that can be sent to the task using the notifications
typedef enum
{
    supervisor_message_RESET            ,
    supervisor_message_SOFT_INTERLOCK   ,
    supervisor_message_POLL         // poll inputs to check PS status
} supervisor_message_t;
// message size
#define xsupervisor_message_SIZE   ( sizeof(supervisor_Command_t) )

// state of task
typedef enum
{
    supervisor_state_ON        = 1  ,
    supervisor_state_INTERLOCK = 20 ,
    supervisor_state_UNDEFINED = 999,   // for catching things that should not happen

    supervisor_state_dummy     = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} supervisor_state_t;

// Interlocks
// TODO: Fix the interlock order
#define NO_INTERLOCKS                   (uint32_t)0
#define EXTERNAL_INTERLOCK_BIT          (uint32_t)(1 << 0)
#define I_PS_INTERLOCK_BIT              (uint32_t)(1 << 1)
#define V_PS_INTERLOCK_BIT              (uint32_t)(1 << 2)
#define I_GUN_SPARKS_INTERLOCK_BIT      (uint32_t)(1 << 5)
#define I_GUN_INTERLOCK_BIT             (uint32_t)(1 << 6)
#define STANDBY_EMISSION_INTERLOCK_BIT  (uint32_t)(1 << 7)
#define TRIGON_EMISSION_INTERLOCK_BIT   (uint32_t)(1 << 8)
#define RESISTANCE_INTERLOCK_BIT        (uint32_t)(1 << 9)
#define PS_PS_TIMEOUT_INTERLOCK_BIT     (uint32_t)(1 << 11)
#define PS_PS_FAULT_INTERLOCK_BIT       (uint32_t)(1 << 13)
#define SOFT_INTERLOCK_BIT              (uint32_t)(1 << 15)

// Warnings
#define NO_WARNINGS                     (uint32_t)0
#define DAC_TIMEOUT_WARNING_BIT         (uint32_t)(1 << 0)
#define GUN_SPARKS_WARNING_BIT          (uint32_t)(1 << 1)
#define STANDBY_TRIGGER_WARNING_BIT     (uint32_t)(1 << 2)
#define NO_TRIGGER_WARNING_BIT          (uint32_t)(1 << 3)
#define dI_dt_LIMITED_WARNING_BIT       (uint32_t)(1 << 4)

// Power supply status bits
#define PS_STATUS_ON_BIT                (uint32_t)(1 << 0)
#define PS_STATUS_CC_CV_BIT             (uint32_t)(1 << 1)
#define PS_STATUS_MAINS_BIT             (uint32_t)(1 << 2)
#define PS_STATUS_FAULT_BIT             (uint32_t)(1 << 3)
#define PS_STATUS_INTERLOCK_BIT         (uint32_t)(1 << 4)

// Digital Inputs
#define PS_FLT_MON_BIT                  (uint32_t)0x00000100
#define PS_INTERLOCK_MON_BIT            (uint32_t)0x00000200
#define PS_MAINS_MON_BIT                (uint32_t)0x00000400
#define PS_CC_CV_MON_BIT                (uint32_t)0x00000800
#define PS_ON_MON_BIT                   (uint32_t)0x00001000

#define VAC_INTERLOCK_BIT               (uint32_t)0x00010000

/****************** LOGGER *******************/
// Commands that can be sent to the task using the notifications
typedef enum
{
    logger_message_START                ,   // start log
    logger_message_STOP                 ,   // stop log
    logger_message_INTERLOCK            ,   // stop log after 1/4 of the log buffer
    logger_message_OSCILLOSCOPE_ENABLE  ,   // run the logger in oscilloscope mode
    logger_message_OSCILLOSCOPE_ARM     ,   // start logging in oscilloscope mode and wait for trigger even to occur
    logger_message_OSCILLOSCOPE_STOP    ,   // disable the the trigger waiting procedure
    logger_message_OSCILLOSCOPE_DISABLE ,   // disable the the trigger waiting procedure
    logger_message_RESET                ,
    logger_message_POLL                     // add reading
} logger_message_t;
// command size
#define xlogger_message_SIZE    ( sizeof(logger_message_t) )

// state of logger
typedef enum
{
    logger_state_OFF                    ,   // logger stopped and ready to start
    logger_state_ON                     ,   // logger running
    logger_state_POSTMORTEM             ,   // logger interlocked and will automatically go to IDLE after one quarter of the buffer
    logger_state_OSCILLOSCOPE_OFF       ,   // logger switched to oscilloscope mode
    logger_state_OSCILLOSCOPE_ON        ,   // logger running in oscilloscope mode waiting for trigger event to occur
    logger_state_OSCILLOSCOPE_TRIGERRED ,   // logger triggered while running in osciloscope mode
    logger_state_OSCILLOSCOPE_FINISHED  ,   // logger triggered while running in osciloscope mode
    logger_state_INTERLOCK  = 20        ,   // logger finished after interlock event
    logger_state_UNDEFINED  = 999       ,   // for catching things that should not happen

    logger_state_dummy      = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} logger_state_t;

// enum to define oscilloscope triggering direction
enum oscilloscope_trig_dir
{
    OSCILLOSCOPE_RISING_EDGE_TRIG   = 0,
    OSCILLOSCOPE_FALLING_EDGE_TRIG  = 1
};

/****************** LOG DUMP *******************/
// state of log dump task
typedef enum
{
    log_dump_WAITING_CONNECTION         ,   // logger stopped and ready to start
    log_dump_CONNECTED                  ,   // logger running
    log_dump_DUMPING                    ,   // logger interlocked and will automatically go to IDLE after one quarter of the buffer
    log_dump_UNDEFINED      = 999   ,   // for catching things that should not happen

    log_dump_dummy          = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} log_dump_state_t;

/****************** Power Supply *******************/
// Messages that can be sent to the task using the notifications
typedef enum
{
    ps_message_OFF          ,   // set PS OFF
    ps_message_ON           ,   // set PS ON
    ps_message_REMOTE       ,   // set PS in remote mode
    ps_message_LOCAL        ,   // set PS in local mode
    ps_message_INTERLOCK    ,   // set PS to Interlock state
    ps_message_RESET        ,   // reset the state to off
    ps_message_POLL             // poll inputs to check PS status
} ps_message_t;
// message size
#define xps_message_SIZE           ( sizeof(ps_Command_t) )

// state of task
typedef enum
{
    ps_state_OFF            ,  // FIL off
    ps_state_ON             ,  // FIL on
    ps_state_FAULT          ,  // FIL fault, caused by PS itself
    ps_state_TRANSIENT      ,  // a transient state between states
    ps_state_LOCAL          ,  // Filament power supply in local control   
    ps_state_TIMEOUT   = 10 ,  // time-out event after state transition, it means the power supply is not responding
    ps_state_INTERLOCK = 20 ,  // FIL interlocked, caused by system
    ps_state_UNDEFINED = 999,  // for catching things that should not happen
    
    ps_state_dummy     = 0xFFFFFFFF // this is included to make sure enum is 32 bit instead of 8 bit 
} ps_state_t;

// state of control (remote / local)
typedef enum
{
    ps_control_REMOTE ,   
    ps_control_LOCAL            
} ps_control_mode_t;

/****************** PARAMETERS *******************/
// ensure all data is 32bit, this is a structure for holding all parameters
typedef struct
{
    /***** Power Supply parameters *****/
    float       I_PS_PS_MAX;                           // unit:A
    float       V_PS_PS_MAX;                           // unit:V
    float       I_PS_MAX;                              // unit:A
    float       I_PS_MIN;                              // unit:A
    float       V_PS_MAX;                              // unit:V
    float       V_PS_MIN;                              // unit:V
    float       V_PS_SETPOINT;                         // unit:V
    float       I_PS_SETPOINT;                         // unit:A

    /***** Gun parameters *****/
    float       I_GUN_PER_V;                            // unit:A/V

    /***** Regulation parameters *****/
    float       TRIG_PERIOD;                            // unit:s
    float       I_GUN_TRIG_REFERENCE;                   // unit:A
    float       DI_DT_MAX;                              // unit:A/s

    /***** Regulation limits *****/
    float       I_GUN_TRIG_REFERENCE_MAX;               // unit:A

    /***** PID loop parameters in idle mode *****/
    float       KP_STANDBY;
    float       KI_STANDBY;
    float       KD_STANDBY;

    /***** PID loop parameters in idle mode *****/
    float       KP_TRIG;
    float       KI_TRIG;
    float       KD_TRIG;

    /***** interlocks and faults *****/
    float       I_PS_INTERLOCK_VAL;                    // unit:A
    float       V_PS_INTERLOCK_VAL;                    // unit:V
    float       I_GUN_INTERLOCK_VAL;                    // unit:A
    float       I_GUN_SPARK_INTERLOCK_VAL;              // unit:A
    uint32_t    I_GUN_SPARK_INTERLOCK_COUNT;
    float       RESISTANCE_HIGH_INTERLOCK_VAL;      // unit:Ohm
    float       RESISTANCE_LOW_INTERLOCK_VAL;       // unit:Ohm
    float       STANDBY_EMISSION_INTERLOCK_VAL;         // unit:A
    float       TRIGON_EMISSION_INTERLOCK_VAL;          // unit:A
    uint32_t    INTERLOCKS_MASK;

    uint32_t    STANDBY_TRIGGER_WARNING_TIME;
    uint32_t    TRIGGER_TIMEOUT_WARNING_TIME;
    
    /***** ADC Channels settings *****/
    uint32_t    I_PS_ADC_CH;
    uint32_t    V_PS_ADC_CH;
    uint32_t    I_GUN_ADC_CH;
    uint32_t    DAC1_FB_ADC_CH;
    uint32_t    DAC2_FB_ADC_CH;
    uint32_t    DAC3_FB_ADC_CH;
    uint32_t    DAC4_FB_ADC_CH;

    uint32_t    ADC_AVERAGE_SAMPLES;

    // ADC channels
    float       ADC_OFFSET[12];                         // unit:V
    float       ADC_GAIN[12];

    /***** DAC Channels settings *****/
    uint32_t    I_PS_DAC_CH;
    uint32_t    V_PS_DAC_CH;

    /***** Ethernet settings *****/
    uint32_t    USES_DHCP;
    
    uint32_t    IP_ADDR[4];
    uint32_t    GATEWAY_ADDR[4];
    uint32_t    DNS_SERVER_ADDR[4];
    uint32_t    NET_MASK[4];
    uint32_t    MAC_ADDR[6];

    // Device info
    uint32_t    DEVICE_ID;

    // Filter coefficients
    float       FILTER_COEFFS[5];
    
    /*********************/
    /***** read only *****/
    /*********************/
    
    // This parameter is set automatically
    uint32_t    PARAMETERS_SETS_IN_FLASH; // number of parameter sets in flash

    // This parameter is set automatically, if this parameter is ever changed the settings will be reset to default
    uint32_t    PARAMETERS_INITIALIZATION_MARKER;
}parameters_t;
#define PARAMETERS_T_SIZE   sizeof (parameters_t)
#define PARAMETER_COUNT     PARAMETERS_T_SIZE / sizeof (uint32_t)

/****************** REGISTERS *******************/
// ensure all data is 32bit, this is a structure for holding all registers used on-line
typedef struct
{
    /*********************/
    /***** read only *****/
    /*********************/
    
    // Firmware version
    float               FIRMWARE_VERSION;

    // states
    machine_state_t     MACHINE_STATE;                  
    ps_state_t          PS_STATE;
    regulator_state_t   REGULATOR_STATE;
    logger_state_t      LOGGER_STATE;
    log_dump_state_t    LOG_DUMP_STATE;
    supervisor_state_t  SUPERVISOR_STATE;

    control_interface_t CONTROL_INTERFACE;

    control_mode_t      CONTROL_MODE;

    // Combined interlocks
    uint32_t            INTERLOCKS;
    uint32_t            FIRST_INTERLOCK;
    uint32_t            SECOND_INTERLOCK;

    // Warnings
    uint32_t            WARNINGS;

    uint32_t            PS_STATUS;

    // regulation stuff
    float               ERROR;                              // unit:A
    float               DRIVE_DIFF;                         // unit:A
    float               DRIVE;                              // unit:A
    uint32_t            TRIGGER_COUNT;
    uint32_t            GUN_SPARKS_COUNT;

    // ADC channels
    float               ADC_OFFSET[12];                     // unit:V
    float               ADC_GAIN[12];

    float               ADC[12];                            // unit:V

    // Analog readings
    float               I_PS_MEAS;                         // unit:A
    float               V_PS_MEAS;                         // unit:V
    float               I_GUN_MEAS;                         // unit:A

    float               RESISTANCE;                     // unit:Ohm

    // DAC settings
    float               DAC_VALUE[4];                       // unit:V

    uint32_t            DIG_INPUTS;

    uint32_t            COUNTER_1HZ;

    // temperature readings
    float               tCC_TEMPERATURE;                    // unit:°C
    float               AGPS_TEMPERATURE;                   // unit:°C

    /**********************/
    /***** read/write *****/
    /**********************/
    float               I_PS_SETPOINT;                     // unit:A
    float               V_PS_SETPOINT;                     // unit:V
    
    float               I_GUN_TRIG_REFERENCE;               // unit:A
    
    float               KP_STANDBY;
    float               KI_STANDBY;
    float               KD_STANDBY;
    
    float               KP_TRIG;
    float               KI_TRIG;
    float               KD_TRIG;
    float               TRIG_PERIOD;                        // unit:s

    float               DI_DT_MAX;                          // unit:A/s

    uint32_t            DIG_OUTPUTS;

    float               DAC_SETPOINT[4];                    // unit:V

    /***** interlocks and faults *****/
    float               I_PS_INTERLOCK_VAL;                // unit:A
    float               V_PS_INTERLOCK_VAL;                // unit:V
    float               I_GUN_INTERLOCK_VAL;                // unit:A
    float               I_GUN_SPARK_INTERLOCK_VAL;          // unit:A
    uint32_t            I_GUN_SPARK_INTERLOCK_COUNT;
    float               RESISTANCE_HIGH_INTERLOCK_VAL;  // unit:Ohm
    float               RESISTANCE_LOW_INTERLOCK_VAL;   // unit:Ohm
    float               STANDBY_EMISSION_INTERLOCK_VAL;     // unit:A
    float               TRIGON_EMISSION_INTERLOCK_VAL;      // unit:A
    uint32_t            INTERLOCKS_MASK;

    uint32_t            OSCILLOSCOPE_TRIG_CHANNEL;
    float               OSCILLOSCOPE_TRIG_LEVEL;            // unit:V
    uint32_t            OSCILLOSCOPE_TRIG_DIR;
    uint32_t            OSCILLOSCOPE_TRIG_POS;              // unit:%

}registers_t;
#define REGISTERS_T_SIZE            sizeof (registers_t)
#define REGISTER_COUNT              REGISTERS_T_SIZE / sizeof (uint32_t)
#define REGISTERS_READ_ONLY_COUNT   67

#endif /* TYPES_H_ */
