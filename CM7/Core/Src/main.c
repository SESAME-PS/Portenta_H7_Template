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
#include "i2c.h"
#include "memorymap.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "application_config.h"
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

unsigned char sdram_data[1000] __attribute__((section(".sdram")));
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// initialize the power management IC
static int initPMIC(void)
{
  /* Setup power supply rails */
  uint8_t data[2];

  //initialize the PMIC registers:
	// LDO2 to 1.8V
  data[0]=0x4F;
  data[1]=0x0;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  /* ATTENTION: if I write this register - the I2C is dead, read ChipID does not work anymore
    * write this register as the last one!
    */
#if 0
  data[0]=0x50;
  data[1]=0xF;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);
#endif

  // LDO1 to 1.0V
  data[0]=0x4c;
  data[1]=0x5;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x4d;
  data[1]=0xF;			//was 0x3
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  // LDO3 to 1.2V
  data[0]=0x52;
  data[1]=0x9;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x53;
  data[1]=0xF;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  for (int i = 0; i < 100000; i++)
    __NOP();

  //charger LED off - duty cycle
  data[0]=0x9C;
  data[1]=(1 << 7);
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  // Disable charger led
  data[0]=0x9E;
  data[1]=(1 << 5);
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  for (int i = 0; i < 100000; i++)
    __NOP();

  // SW3: set 2A as current limit
  // Helps keeping the rail up at wifi startup
  data[0]=0x42;
  data[1]=(2);
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  for (int i = 0; i < 100000; i++)
    __NOP();

  // Change VBUS INPUT CURRENT LIMIT to 1.5A
  data[0]=0x94;
  data[1]=(20 << 3);		//0xA0
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  // SW2 to 3.3V (SW2_VOLT) !!!
  // this changes to 3.3V for MCU and board!
  /* we can set here 3.3V, but:
    * it has to be done before PMIC has started, when PMIC has entered RUN state,
    * any write does not change anymore, so, it must be done as the very first initialization,
    * resetting MCU does not help: PMIC is not reset, just via power cycle, so, this code
    * must be the first done after power cycle, not later again
    */
  data[0]=0x38;
  data[1]=0x7;			//7 = 3.3V, was 0x6 = 3.0V
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x39;
  data[1]=0x6;			//6 = 3.0V, 7 = 3.3V, 5 = 2.5 - but I do not see it
  /*
    * it depends on SW1 config!:
    * if SW1 0x32 is 0x06 (3.0V) : in STANDBY we see on SW2 2.7V
    * if SW1 0x32 is 0x07 (3.0V) : in STANDBY we see correct SW2 3.0V
    */
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x3A;
  data[1]=0x6;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x3B;
  data[1]=0xF;				//was 0xF - 0x1 to change to STANDBY voltage!
  /* this allows to toggle via STANDBY (PJ0 = high) to standby voltage 3.0V - IT WORKS */
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  // SW1 to 3.3V (SW1_VOLT) !!!
  /* no idea if RUN vs. STANDBY works on SW1 (does not look like)
    * this is SW1 as VCAP - MCU digital voltage supply
    */
  data[0]=0x32;
  data[1]=0x7;			//7 = 3.3V, was 0x6 = 3.0V - works to change here
  /* 6 = 3.0V for MCU, VCAP, but it influences the SW2 STANDBY voltage: down to 2.7V! */
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x33;
  data[1]=0x6;			//but STANDBY mode is not entered - why not?
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x34;
  data[1]=0x6;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

  data[0]=0x35;
  data[1]=0xF;				//was 0xF - 0x1 to change to STANDBY voltage - does NOT work
  /* ATT: if we set this to 0x1: on STANDBY the SW2 is just 2.0V - USB-C UART dead, but core still running
    * the SW1, VCAP, MCU digital voltage goes to 2.1V
    * WHY?
    */
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

#if NOT_EFFECTIVE_DUE_TO_OTP
    // SW3 to 3.3V (SW3_VOLT) !!! does not seem to have effect
    // I2C pull-ups remain on 3.1V
    /* Reason: SW3 gets all the parameters only from OTP, not via register write,
      * so, we cannot change: it remains on SW3_VOLT as 0xD = 3.1V (all voltages use the same parameter)
      * it looks like this voltage we see on I2C pull-ups (measure SDA or SCL voltage)
      * SW3 does not have DVFS! (no difference RUN, STANDBY, SLEEP - all the same */
      */
    data[0]=0x3E;
    data[1]=0xF;
    HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

    data[0]=0x3F;
    data[1]=0xF;
    HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

    data[0]=0x40;
    data[1]=0xF;
    HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);

    data[0]=0x41;
    data[1]=0xF;
    HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);
#endif

#if 1
  for (int i = 0; i < 100000; i++)
    __NOP();
  data[0]=0x50;
  data[1]=0xF;
  HAL_I2C_Master_Transmit(&hi2c1, 0x08 << 1, data, sizeof(data), 100);
#endif

  /* Remark:
    * it looks like: we can write the register again after done once already
    * on power-up, but no effects.
    * We need a power cycle of the board to make changes done here effective!
    */

  return 0;		//OK
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  GPIO_InitTypeDef GPIO_InitStruct;

	__HAL_RCC_GPIOJ_CLK_ENABLE();

	HAL_GPIO_WritePin(GPIOJ, GPIO_PIN_0, GPIO_PIN_RESET);				//drive pin output low when enabled = RUN mode
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pin = GPIO_PIN_0;
	HAL_GPIO_Init(GPIOJ, &GPIO_InitStruct);

  /* Copy CM4 code from Flash to D2_SRAM3 memory*/
  // first SRAM3 should be clocked from m7 and not with Domain 2
  __HAL_RCC_D2SRAM3_CLK_ENABLE();
  // memcpy((void *)D2_SRAM3_BASE,  &cm4_code_start, 0x6000);

  #if defined (CM4_BOOT_RAM)
    #pragma message "CM4 booting from RAM, set it up correctly"
    /* Configure the boot address for CPU2 (Cortex-M4) */
    HAL_SYSCFG_CM4BootAddConfig(SYSCFG_BOOT_ADDR0, D2_SRAM3_BASE);
  #else
    #pragma message "CM4 booting from FLASH, nothing to change"
  #endif
  // boot m4
  HAL_RCCEx_EnableBootCore(RCC_BOOT_C2);

  /* USER CODE END 1 */
/* USER CODE BEGIN Boot_Mode_Sequence_0 */
  int32_t timeout;
/* USER CODE END Boot_Mode_Sequence_0 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
  
  /* Enable I-Cache---------------------------------------------------------*/
  #if (ENABLE_ICACHE == 1)
    SCB_EnableICache();
  #endif


  /* Enable D-Cache---------------------------------------------------------*/
  #if (ENABLE_DCACHE == 1)
    SCB_EnableDCache();
  #endif

  /* Wait until CPU2 boots and enters in sleep mode*/
  for (uint32_t i = 0; i<1000000; i++)
  {
    __NOP();
  }

/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* Enable oscillator pin */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  GPIO_InitTypeDef  gpio_osc_init_structure;
  gpio_osc_init_structure.Pin = GPIO_PIN_1;
  gpio_osc_init_structure.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_osc_init_structure.Pull = GPIO_PULLUP;
  gpio_osc_init_structure.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOH, &gpio_osc_init_structure);
  HAL_Delay(10);
  HAL_GPIO_WritePin(GPIOH, GPIO_PIN_1, 1);

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();
/* USER CODE BEGIN Boot_Mode_Sequence_2 */
/* When system initialization is finished, Cortex-M7 will release Cortex-M4 by means of
HSEM notification */
/*HW semaphore Clock enable*/
__HAL_RCC_HSEM_CLK_ENABLE();
/*Take HSEM */
HAL_HSEM_FastTake(HSEM_ID_0);
/*Release HSEM in order to notify the CPU2(CM4)*/
HAL_HSEM_Release(HSEM_ID_0,0);
/* wait until CPU2 wakes up from stop mode */
timeout = 0xFFFF;
while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0));
if ( timeout < 0 )
{
Error_Handler();
}
/* Wait until CPU2 fully wakes up from sleep mode */
for (uint32_t i = 0; i<1000000; i++)
{
  __NOP();
}
/* USER CODE END Boot_Mode_Sequence_2 */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI2_Init();
  MX_TIM3_Init();
  MX_SPI5_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  initPMIC();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
	  HAL_Delay(500);
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_SMPS_1V8_SUPPLIES_LDO);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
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

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM5 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM5)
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
