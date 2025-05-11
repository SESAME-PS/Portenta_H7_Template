/*
 * flash.h
 *
 * Created: 2/7/2021 3:29:01 PM
 *  Author: Sofian.jafar
 */ 

#ifndef FLASH_H_
#define FLASH_H_

#include "apptypes.h"

typedef enum {
    ERASE_FLASH,
    NO_ERASE_FLASH
} erase_flash_t;

// two lists of parameters, one is used online, the other is for reading and storing paramters in flash
extern parameters_t PARS;

/*************************************
    Static functions prototypes
 ************************************/
/*
 * change value of parameter using it's address in the struct
 */
void vSetParameter(uint32_t address, uint32_t value, reply_t * reply);

/*
 * get value of parameter using it's address in the struct as uint32_t
 */
uint32_t uGetParameter(uint32_t address, reply_t * reply);


/*
 * write parameters struct to flash
 */
void vWriteParametersToFlash(parameters_t * parList, erase_flash_t erase);

/*
 * read parameters struct from flash
 */
void    vReadParametersFromFlash(parameters_t * parList);

void    init_Parameters(void);

#endif /* FLASH_H_ */
