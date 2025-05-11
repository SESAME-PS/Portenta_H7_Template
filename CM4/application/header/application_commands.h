/*
 * application_commands.h
 *
 * Created: 11/8/2018 10:37:13 AM
 *  Author: Sofian.jafar
 */ 


#ifndef APPLICATION_COMMANDS_H_
#define APPLICATION_COMMANDS_H_

#include <stdbool.h>
#include "apptypes.h"

extern reply_t SYS_COMMAND_OK;
extern reply_t READ_REGISTER_OK;
extern reply_t WRITE_REGISTER_OK;
extern reply_t READ_PARAMETER_OK;
extern reply_t WRITE_PARAMETER_OK;
extern reply_t CONTROL_INTERFACE_OK;
extern reply_t SYS_COMMAND_ERROR;
extern reply_t INPUT_TYPE_ERROR;
extern reply_t PACKET_SIZE_ERROR;
extern reply_t ADDRESS_OUT_OF_RANGE_ERROR;
extern reply_t PERMISSION_ERROR;
extern reply_t CONTROL_INTERFACE_ERROR;
extern reply_t SYNTAX_ERROR;
extern reply_t PARAMETERS_ERROR;

void vRegisterApplicationCLICommands( void );
void initializeReplies( void );

extern volatile uint32_t controllingTaskNumber;
extern volatile uint32_t USBTaskNumber;
extern volatile uint32_t TCPDatastreamTaskNumber;
extern volatile uint32_t UDPDatastreamTaskNumber;
extern volatile uint32_t TCP_CLITaskNumber;

bool processSysCommand(sys_command_t command, uint32_t value, reply_t *reply);

bool processControlInterfaceCommand();

#endif /* APPLICATION_COMMANDS_H_ */