/*
 * regulator.c
 *
 * Created: 1/10/2019 1:57:03 PM
 *  Author: Sofian.jafar
 */ 

/* own header file */
#include "regulator.h"

/* Standard includes. */
#include <stdint.h>
#include <math.h>

/* app includes. */
#include "application_config.h"

#include "parameters.h"
#include "registers.h"
#include "supervisor.h"
#include "machine.h"
#include "pi_controller.h"

// Task handle
TaskHandle_t        xCreatedRegulatorTask;

typedef struct {
    float V_PS_SETPOINT_previous;
}previous_setpoints_t;

static inline void update_setpoints(previous_setpoints_t* setpoints)
{
    //check if setpoints have changed
    if (setpoints->V_PS_SETPOINT_previous != REGS.V_PS_SETPOINT)
    {
        //write_V_PS(REGS.V_PS_SETPOINT);
        setpoints->V_PS_SETPOINT_previous = REGS.V_PS_SETPOINT;
    }
}

static inline void zero_setpoints(previous_setpoints_t* setpoints)
{
    //write_I_PS(0);
    //write_V_PS(0);
    setpoints->V_PS_SETPOINT_previous = 0;
}

// this function will be triggered by Gun Trigger interrupt
static void triggerReceived(void)
{
    BaseType_t xHigherPriorityTaskWoken;

    /* xHigherPriorityTaskWoken must be initialised to pdFALSE.  If calling
    xTaskNotifyFromISR() unblocks the handling task, and the priority of
    the handling task is higher than the priority of the currently running task,
    then xHigherPriorityTaskWoken will automatically get set to pdTRUE. */
    xHigherPriorityTaskWoken = pdFALSE;

    /* Unblock the handling task so the task can perform any processing necessitated
    by the interrupt.  xHandlingTask is the task's handle, which was obtained
    when the task was created.  The handling task's 0th notification value
    is bitwise ORed with the interrupt status - ensuring bits that are already
    set are not overwritten. */
    xTaskNotifyFromISR( xCreatedRegulatorTask,
                               regulator_message_TRIG,
                               eSetValueWithOverwrite,
                               &xHigherPriorityTaskWoken );

    // increment trigger counter
    REGS.TRIGGER_COUNT++;

    /* Force a context switch if xHigherPriorityTaskWoken is now set to pdTRUE.
    The macro used to do this is dependent on the port and may be called
    portEND_SWITCHING_ISR. */
    portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

/**
 * Enable interrupt for handling SH_TRIG pin
 */
static void GUN_TRIGGER_EXT_INTR(void)
{
//  TODO: Enable the trigger once pin is decided    
// this seems to be required
//    ext_irq_enable(SH_TRIG);
//    ext_irq_disable(SH_TRIG);
//
//    // register ADC_READY() as callback function for interrupt
//    ext_irq_register(SH_TRIG, triggerReceived);
}

/*
 * The ragulator task.
 */
static void prvRegulatorTask( void *pvParameters );

void task_app_regulator_create(void)
{
    /* Create the task that handles the CLI. */
    if (xTaskCreate(prvRegulatorTask, REGULATOR_TASK_NAME, REGULATOR_TASK_STACK_SIZE, NULL, REGULATOR_TASK_PRIORITY, &xCreatedRegulatorTask)
        != pdPASS) {
        while (1) {
            ;
        }
    }
}
/*-----------------------------------------------------------*/

static void prvRegulatorTask( void *pvParameters )
{
    /* this is to get around compiler complaining about improper type of variable 
     * complain from xTaskNotifyWait */
    union {
    uint32_t            xReceived_message;
    regulator_message_t Received_message;
    } message;

    // struct for holding the PI, all memebers are initialized to zero automatically
    pi_controller_t pi_controller;

    // struct for holding previous setpoints of power supplies
    previous_setpoints_t prev_setpoints;
	
	prev_setpoints.V_PS_SETPOINT_previous = 0;

    // counter for continuous sparks
    uint32_t    spark_counter           = 0;

    /* Used for detecting if a trigger is being received at TRIGON mode
    /  updated to the 1Hz counter everytime trigon is started */
    uint32_t    trigon_time             = 0;
    /* Used for detecting if trigger is being received while not in TRIGON mode
    /  updated to the 1Hz counter everytime a trigger is received */
    uint32_t    trigger_received_time   = 0;

    REGS.REGULATOR_STATE  = regulator_state_UNDEFINED;

    //  enable extrenal interupt for detecting the trigger
//    GUN_TRIGGER_EXT_INTR();
    
    for(;;)
    {
        // wait for a command message
        xTaskMessageWait(&(message.xReceived_message));
        
        switch (message.Received_message)
        {
            case regulator_message_OFF:
                if (REGS.REGULATOR_STATE == regulator_state_STANDBY || 
                    REGS.REGULATOR_STATE == regulator_state_RAMPINGUP ||
                    REGS.REGULATOR_STATE == regulator_state_TRIGON)
                {
                    // here the regulator must ramp down the current then MACHINE will set power supplies off
                    REGS.REGULATOR_STATE = regulator_state_RAMPINGDN;
                }
                break;
            case regulator_message_STANDBY:
                if (REGS.REGULATOR_STATE == regulator_state_OFF)
                {
                    // zero all control loop variables
                    reset_pi_controller(&pi_controller);

                    // reset spark counter
                    REGS.GUN_SPARKS_COUNT = 0;

                    // set output values for power supplies
                    update_setpoints(&prev_setpoints);

                    // here the regulator must ramp up the current to standby values
                    REGS.REGULATOR_STATE = regulator_state_RAMPINGUP;
                }
                else if (REGS.REGULATOR_STATE == regulator_state_TRIGON)
                {
                    /* Controller goes back to standby mode, regulation will continue.
                    /  reset previous error only. */
                    pi_controller.error_previous = 0;
                    // the regulator can directly switch to standby state and take over the regulation
                    REGS.REGULATOR_STATE = regulator_state_STANDBY;
                }
                break;
            case regulator_message_TRIGON:
                if (REGS.REGULATOR_STATE == regulator_state_STANDBY)
                {
                    //regulation will continue, do not reset all previous values
                    pi_controller.error_previous = 0;
                    // reset the trigon timer
                    trigon_time = REGS.COUNTER_1HZ;
                    //reset triger counter
                    REGS.TRIGGER_COUNT = 0;
                    //reset sparks counter
                    spark_counter = 0;
                    // the regulator is in TRIGON and waits for interrupt based triggers
                    REGS.REGULATOR_STATE = regulator_state_TRIGON;
                }
                break;
            case regulator_message_INTERLOCK:
                // set output values for power supplies to zeroes
                zero_setpoints(&prev_setpoints);

                REGS.REGULATOR_STATE = regulator_state_OFF;
                break;
            case regulator_message_RESET:
                if (REGS.REGULATOR_STATE == regulator_state_UNDEFINED)
                    REGS.REGULATOR_STATE = regulator_state_OFF;
                break;            
            /* STANDBY, RAMPINGUP and RAMPINGDN regulation loop */
            case regulator_message_POLL:
                if ( (REGS.REGULATOR_STATE == regulator_state_STANDBY) || 
                     (REGS.REGULATOR_STATE == regulator_state_RAMPINGUP) ||
                     (REGS.REGULATOR_STATE == regulator_state_RAMPINGDN) )
                {
                    /* PI loop runs for STANDBY, RAMPINGUP and RAMPINGDN*/
                    // check if regualtion registers changed, if yes update the controller parameters
                    update_pi_controller(&pi_controller, STANDBY_CONTROLLER);

                    //check if setpoints have changed and apply changes
                    update_setpoints(&prev_setpoints);

                    /* Calculate the error for the regulation loop
                    /  get the value for the reference register if ramping up or in standby
                    /  set the reference to zero if ramping down */
                    if ( (REGS.REGULATOR_STATE == regulator_state_STANDBY) || 
                         (REGS.REGULATOR_STATE == regulator_state_RAMPINGUP) )
                        {
                            // TODO: Change reference to the correct register
                            // pi_controller.error  = REGS.ref_register - read_I_HV();
                            // calculate difference in output value and limit it
                            calculate_pi_controller_drive(&pi_controller);
                        }
                    else if (REGS.REGULATOR_STATE == regulator_state_RAMPINGDN)
                        {
                            // ramp down the drive value by the maximum allowed dI/dt
                            rampdown_pi_controller_drive(&pi_controller);
                        }

                    // write drive value to power supply
                    //write_I_PS(pi_controller.drive);

                    // write regulation values to registers
                    update_pi_controller_drive_registers(&pi_controller);

                    /* measure resistance only if the expected output from the is more than 1A
                       This is done to remove the initial error from the voltage measurement */
                    if (REGS.DRIVE > 1)
                        REGS.RESISTANCE = REGS.V_PS_MEAS / REGS.I_PS_MEAS;

                    // detect arrival at STANDBY state
                    // TODO: Change reference to the correct register
                    // if ( (REGS.REGULATOR_STATE == regulator_state_RAMPINGUP) && 
                    //      (read_I_HV() > (REGS.ref_register * 0.98)) )
                    // {
                    //     REGS.REGULATOR_STATE = regulator_state_STANDBY;
                    // }
                    // detect arrival at off state
                    else if ( (REGS.REGULATOR_STATE == regulator_state_RAMPINGDN) && 
                              (REGS.DRIVE <= pi_controller.drive_diff_max) )
                    {
                        // set output values for power supplies to zeroes
                        zero_setpoints(&prev_setpoints);

                        REGS.REGULATOR_STATE = regulator_state_OFF;
                        
                        // show that the output is not limited anymore
                        unset_bit(REGS.WARNINGS, dI_dt_LIMITED_WARNING_BIT);
                    }
                }
                else if (REGS.REGULATOR_STATE == regulator_state_TRIGON)
                {
                    // if system is in TRIGON mode and no trigger is being received show a warning and return to Standby
                    if ( (REGS.COUNTER_1HZ - trigon_time) >= PARS.TRIGGER_TIMEOUT_WARNING_TIME )
                    {
                        set_bit(REGS.WARNINGS, NO_TRIGGER_WARNING_BIT);
                        // Disable TRIGON state and take regulator to STANDBY state.
                        xTaskNotify(xCreatedMachineTask , machine_message_STANDBY   , eSetValueWithOverwrite);
                    }
                    
                    /* measure resistance only if the expected output from the is more than 1A
                       This is done to remove the initial error from the voltage measurement */
                    if (REGS.DRIVE > 1)
                        REGS.RESISTANCE = fabsf(REGS.V_PS_MEAS / REGS.I_PS_MEAS);
                }

                // if enough time has passed and trigger is no longer received remove the warning
                if ( (REGS.COUNTER_1HZ - trigger_received_time) >= PARS.STANDBY_TRIGGER_WARNING_TIME)
                    unset_bit(REGS.WARNINGS, STANDBY_TRIGGER_WARNING_BIT);
                break;
            /* TRIGGER ON regulation loop */
            case regulator_message_TRIG:
                // delay 25ms for gun current signal to settle from sample and hold circuit
                vTaskDelay(portTICK_PERIOD_MS * 25);
                
                if (REGS.REGULATOR_STATE == regulator_state_TRIGON)
                {
                    // check if kp or ki changed
                    update_pi_controller(&pi_controller, TRIGON_CONTROLLER);

                    update_setpoints(&prev_setpoints);
                    
                    // limit I_GUN_TRIG_REFERENCE_MAX
                    REGS.I_GUN_TRIG_REFERENCE = fminf(REGS.I_GUN_TRIG_REFERENCE, PARS.I_GUN_TRIG_REFERENCE_MAX);
                    
                    /* Checking for Gun sparks interlock, if a spark is detected, do not use 
                    the high current value for regulation, instead use the previous value. */
                    if ( fabsf(REGS.I_GUN_MEAS) > REGS.I_GUN_SPARK_INTERLOCK_VAL)
                    {
                        // if this is the first spark reset the counter in the registers
                        if (spark_counter == 0)
                        {
                            REGS.GUN_SPARKS_COUNT = 0;
                            // add to warnings
                            set_bit(REGS.WARNINGS, GUN_SPARKS_WARNING_BIT);
                        }
                        
                        // count the sparks
                        spark_counter++;
                        // store the sparks count in the registers for user access
                        REGS.GUN_SPARKS_COUNT = spark_counter;

                        // if spark count is exceeded
                        if (spark_counter >= REGS.I_GUN_SPARK_INTERLOCK_COUNT)
                        {
                            setInterlock(I_GUN_SPARKS_INTERLOCK_BIT);
                        }

                        // set error value to zero to limit the change
                        pi_controller.error = 0;
                    }
                    else
                    {
                        // No spark detected, reset spark counter
                        spark_counter = 0;
                        
                        /* don't reset the sparks counter in the registers (REGS.GUN_SPARKS_COUNT) because it is only 
                           done when sparks start again this way sparks can be seen even if no interlock is caused */
                        
                        // calculate error value with the measured I_GUN value
                        pi_controller.error = REGS.I_GUN_TRIG_REFERENCE - REGS.I_GUN_MEAS;
                    }
                    
                    // calculate required drive value in the control loop
                    calculate_pi_controller_drive(&pi_controller);

                    // write drive value to power supply
                    //write_I_PS(pi_controller.drive);

                    // write regulation values to registers
                    update_pi_controller_drive_registers(&pi_controller);

                    /* the regulation algorithm has ended here, the rest is for checks */
                    
                    // Trigger is received in TRIGON mode, remove the warning
                    unset_bit(REGS.WARNINGS, STANDBY_TRIGGER_WARNING_BIT);
                    // reset trigger received time
                    trigger_received_time   = REGS.COUNTER_1HZ;
                    // reset the time for for keeping track of missing triggers
                    trigon_time             = REGS.COUNTER_1HZ;
                }
                else
                {
                    // Trigger received while not in TRIGON Mode
                    set_bit(REGS.WARNINGS, STANDBY_TRIGGER_WARNING_BIT);
                    // reset trigger received time
                    trigger_received_time = REGS.COUNTER_1HZ;
                }
                break;
            default:
                break;
        }
    }
}

regulator_state_t get_regulator_state(void)
{
    return REGS.REGULATOR_STATE;
}

const char * get_regulator_state_string(void)
{
    switch (REGS.REGULATOR_STATE)
    {
        case regulator_state_OFF:
            return "OFF";
            break;
        case regulator_state_RAMPINGUP:
            return "RAMPINGUP";
            break;
        case regulator_state_RAMPINGDN:
            return "RAMPINGDN";
            break;
        case regulator_state_STANDBY:
            return "STANDBY";
            break;
        case regulator_state_TRIGON:
            return "TRIGON";
            break;
        case regulator_state_UNDEFINED:
            return "UNDEFINED";
            break;
        default:
            return "";
            break;
    }
}
