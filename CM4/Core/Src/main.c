/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "fatfs.h"
#include "tim.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>

#include "application_commands.h"
#include "LED.h"
#include "console.h"

#include "machine.h"
#include "logger.h"
#include "supervisor.h"
#include "regulator.h"
#include "ps.h"
#include "FreeRTOSTimer.h"
#include "TCPIP.h"
#include "parameters.h"
#include "registers.h"
#include "application_config.h"
#include "ADC.h"
#include "firmware.h"
#include "TCPDebugLog.h"

#include "usb_device.h"
#include "application_config.h"

#include "sdmmc.h"
#include "QSPI.h"
#include "sdcard_logger.h"

#include "FreeRTOS.h"
#include "task.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#ifndef HSEM_ID_0
#define HSEM_ID_0 (0U) /* HW semaphore 0*/
#endif

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern  const char * cm4_code_start; /* section containing CM4 Code */

volatile uint32_t SD_card_detected;

unsigned char sdram_data[1000] __attribute__((section(".sdram")));

// a persistent indicator for power on reset after applying power for the first time
uint32_t resetDetectFlag __attribute__( (section( ".noinit_data" ) ) );

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
  // set the address of the Vector Table if M4 core is booting from RAM
#if defined (CM4_BOOT_RAM)
  #pragma message "CM4 booting from RAM, set it up correctly"
  /* change the pointer of the vector table to RAM */
  SCB->VTOR = D2_SRAM3_BASE;
#else
  #pragma message "CM4 booting from FLASH, nothing to change"
#endif
  /*HW semaphore Clock enable*/
  __HAL_RCC_HSEM_CLK_ENABLE();
  /* Activate HSEM notification for Cortex-M4*/
  HAL_HSEM_ActivateNotification(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));
  /*
  Domain D2 goes to STOP mode (Cortex-M4 in deep-sleep) waiting for Cortex-M7 to
  perform system initialization (system clock config, external memory configuration.. )
  */
  HAL_PWREx_ClearPendingEvent();
  HAL_PWREx_EnterSTOPMode(PWR_MAINREGULATOR_ON, PWR_STOPENTRY_WFE, PWR_D2_DOMAIN);

  /* Clear HSEM flag */
  __HAL_HSEM_CLEAR_FLAG(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));
  /* Deactivate HSEM notification for Cortex-M4*/
  HAL_HSEM_DeactivateNotification(__HAL_HSEM_SEMID_TO_MASK(HSEM_ID_0));

/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  HAL_Delay(1);
  MX_DMA_Init();
  HAL_Delay(1);
  MX_FMC_Init();
  HAL_Delay(10);
  MX_TIM2_Init();
  HAL_Delay(1);
  /* USER CODE BEGIN 2 */

  // wait for perephirals to properly start
  HAL_Delay(10);

  // This must be initialized after initializing sdram
  QSPI_Init();
  
  // a modified version of uSD card initialization that does not get stuck if no sd card present
  // initialize to zero, if a card is detected it will be 1;
  SD_card_detected = 0;
  MX_SDMMC2_SD_Init_User();

  // an example of writing to sd card
  // sdWriteTest();

  // automatic power reset on power up, sometimes needed for the first time
  // if ( resetDetectFlag != RESET_DETECT_FLAG_VALUE )
  // {
  //   resetDetectFlag = RESET_DETECT_FLAG_VALUE;

  //   // do the expected delay before resetting
  //   HAL_Delay(FIRST_RESET_DELAY_MS);

  //   HAL_NVIC_SystemReset();
  // }

  /* Enable USB PHY pin */
  __HAL_RCC_GPIOJ_CLK_ENABLE();
  GPIO_InitTypeDef  gpio_usb_init_structure;
  gpio_usb_init_structure.Pin = GPIO_PIN_4;
  gpio_usb_init_structure.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_usb_init_structure.Pull = GPIO_PULLUP;
  gpio_usb_init_structure.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOJ, &gpio_usb_init_structure);
  HAL_Delay(10);
  HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, 0);
  HAL_Delay(10);
  HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_4, 1);
  // wait for USB PHY to properly start
  HAL_Delay(10);

  // Must be called only after 3.1V power supply has setlled and the PJ_4 is pulled high
  MX_USB_DEVICE_Init();

  // an example of writing to sd card
  // sdWriteTest();

  /* initialize control interfaces error and their respective strings */    
  initializeReplies();

  // initialize parameters and read them from Flash, must be done before any application code
  init_Parameters();

  // initialize registers from parameters, must be done before any application code
  init_Registers();

  // Initialize FreeRTOS+TCP
  TCPIP_init();
  
  // Register user defined CLI commands
  vRegisterApplicationCLICommands();

  // Task for toggling LED periodically
  task_app_led_create();

  // start Tasks to handle USB serial link
  usb_uart_start();

  // Start sdcard logging task
  task_app_sdcard_logger_create();
  
  startFreeRTOSTaskTimers();
  
  /* Start scheduler */
  vTaskStartScheduler();

  /* We should never get here as control is now taken by the scheduler */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  // HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
    HAL_GPIO_TogglePin(LED_G_GPIO_Port, LED_G_Pin);
	  HAL_Delay(200);
  }
  /* USER CODE END 3 */
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_SDMMC|RCC_PERIPHCLK_SPI2;
  PeriphClkInitStruct.PLL2.PLL2M = 5;
  PeriphClkInitStruct.PLL2.PLL2N = 72;
  PeriphClkInitStruct.PLL2.PLL2P = 4;
  PeriphClkInitStruct.PLL2.PLL2Q = 3;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.SdmmcClockSelection = RCC_SDMMCCLKSOURCE_PLL2;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void vApplicationMallocFailedHook( void )
{
    /* Called if a call to pvPortMalloc() fails because there is insufficient
    free memory available in the FreeRTOS heap.  pvPortMalloc() is called
    internally by FreeRTOS API functions that create tasks, queues, software
    timers, and semaphores.  The size of the FreeRTOS heap is set by the
    configTOTAL_HEAP_SIZE configuration constant in FreeRTOSConfig.h. */
    FreeRTOS_printf( ("Memory Allocation Failed") );
    configASSERT(true);
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName )
{
    /* Called whenever memory is not found by task in its task stack */
    FreeRTOS_printf( ("%s: stack overflow", pcTaskName) );
    configASSERT(true);
}

// TODO: Remove later
void vAssertCalled( const char * pcFile,
                    uint32_t ulLine )
{
    volatile char * pcFileName = ( volatile char * ) pcFile;
    volatile uint32_t ulLineNumber = ulLine;

    ( void ) pcFileName;
    ( void ) ulLineNumber;

    taskDISABLE_INTERRUPTS();
    {
        while( 1 )
        {
        }
    }
    taskENABLE_INTERRUPTS();
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM4 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM4)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
