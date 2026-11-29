/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "cmsis_os.h"
#include "stdio.h"
#include "string.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE BEGIN Includes */
#include <stdio.h>

// 🚀 THE FIX: Redirects standard core vectors to the FreeRTOS scheduler functions
#define SVC_Handler     vPortSVCHandler
#define PendSV_Handler  xPortPendSVHandler
//#define SysTick_Handler xPortSysTickHandler
/* USER CODE END Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart2;

/* Definitions for UART_task */
osThreadId_t UART_taskHandle;
const osThreadAttr_t UART_task_attributes = {
  .name = "UART_task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
osThreadId_t BlinkLedTaskHandle;
const osThreadAttr_t BlinkLedTAsk_attributes = {
		.name = "BlinkLedTask",
		.stack_size = 128*4,
		.priority = (osPriority_t) osPriorityNormal,
};
osThreadId_t Print_TaskHandle;
const osThreadAttr_t PrintTask_attributes = {
		.name = "PrintTask",
		.stack_size = 128*4,
		.priority = (osPriority) osPriorityNormal,
};
/* USER CODE BEGIN PV */
volatile uint16_t ADC_READING_BUF = 0;
char tx_buf[50];
char DMA_UART_RING_BUF[64];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART2_UART_Init(void);
void Start_UART_task(void *argument);
void StartBlinkLed_Task(void *argument);
void start_PrintToMinicom_Task(void * argument);
void DMA_Init(void){
	//DMA2_STREAM0 CHANNEL O FOR ADC1 CH 1
	 RCC->AHB1ENR |= (1 << 21) | (1 << 22);
	 RCC->APB2ENR |= (1 << 8);
	DMA2_Stream0->CR &= ~(1 << 0);
	//WAIT TILL DMA DISABLE
	while(DMA2_Stream0->CR & (1 << 0));

	DMA2_Stream0 -> CR |= (1 << 13)|(1 << 11);
	 DMA2_Stream0->CR |= (1 << 8); // circular mode
	DMA2_Stream0->M0AR = (uint32_t)&ADC_READING_BUF;
	DMA2_Stream0->PAR = (uint32_t)&ADC1->DR;
	DMA2_Stream0->NDTR = 1;
	DMA2_Stream0->CR |= (1 << 0);
	//DMA1 STREAM6 CH4 CONFIGURATION FOR UART2 TX
	DMA1_Stream6->CR &= ~(1 << 0);
		//WAIT TILL DAM DISABLE
		while(DMA1_Stream6->CR & (1 << 0));


	DMA1_Stream6->CR &= ~(7U << 25);
	DMA1_Stream6->CR |= (4U << 25);	//channel 4 selecton
	DMA1_Stream6->CR &= ~((3 <<13)|(3 << 11));	//memory size is 8 bit
	DMA1_Stream6->CR |= (1 << 6);	// direction memory to peripheral
	DMA1_Stream6->CR |= (1 << 4); // transmission complete flag enable
	DMA1_Stream6 ->M0AR = (uint32_t)&tx_buf;
	DMA1_Stream6->CR |= (1 << 10);  // increment memory
	DMA1_Stream6->PAR = (uint32_t)&USART2->DR;

	ADC1->CR2 |= (1 << 0);  // ADON: Turn the ADC physical power switch ON!
	ADC1->CR2 |= (1 << 1);  // CONT: Force continuous sampling loops

// for dma rx  for receiving from minicom
	DMA1_Stream5->CR &= ~(1 << 0);
	while (DMA1_Stream5->CR & (1 << 0));

	DMA1_Stream5->CR &= ~(7U << 25);
	DMA1_Stream5->CR |= (4U << 25);	//channel 4 selecton
	DMA1_Stream5->CR &= ~((3 <<13)|(3 << 11));	//memory size is 8 bit

	//this bellow line desides tx or rx function is takes place
	DMA1_Stream5->CR &= ~((1 << 6)|(1 << 7));	// direction peripheral to memory
	DMA1_Stream5->CR &= ~(1 << 4); // transmission complete flag disaable as circular buf is there ndtr never becomes zero
	DMA1_Stream5 ->CR |= (1 << 8); //
	DMA1_Stream5->CR |= (1 << 10);  // increment memory
	DMA1_Stream5->PAR = (uint32_t)&USART2->DR;
	DMA1_Stream5 ->M0AR = (uint32_t)&DMA_UART_RING_BUF;

	DMA1_Stream5 ->CR |= (1 << 0); // enable dma1 stream 5


}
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
	HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  DMA_Init();
  MX_ADC1_Init();

  MX_USART2_UART_Init();

  // dma request
  USART2->CR1 |= (1 << 4); //ENABLE IDLE LINE INTRUPT IDLEIE
  ADC1->CR2   |= (1 << 8) | (1 << 9);
  USART2->CR3 |= (1 << 6);//DMA request
  NVIC_SetPriority(DMA1_Stream6_IRQn, 5); // Set a safe priority for RTOS (5 to 15)
  NVIC_EnableIRQ(DMA1_Stream6_IRQn);      // Unlocks the gate!


  // Start the initial continuous ADC conversions
  //ADC1->CR2   |= (1 << 30);

  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of UART_task */
  UART_taskHandle = osThreadNew(Start_UART_task, NULL, &UART_task_attributes);
  BlinkLedTaskHandle = osThreadNew(StartBlinkLed_Task,NULL,&BlinkLedTAsk_attributes);
  Print_TaskHandle = osThreadNew(start_PrintToMinicom_Task,NULL,&PrintTask_attributes);
  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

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
  // 1. Enable the power management interface clock gate
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  // 2. Manually toggle the Internal High-Speed RC Oscillator (HSI) hardware bit directly
  RCC->CR |= RCC_CR_HSION;

  // 3. Wait for the HSI hardware stabilizer bit to snap ON (takes microseconds, fully safe)
  while((RCC->CR & RCC_CR_HSIRDY) == 0);

  // 4. Connect the system clock multiplexer directly to HSI
  RCC->CFGR &= ~RCC_CFGR_SW; // Clear clock switch bits
  RCC->CFGR |=  RCC_CFGR_SW_HSI; // Select HSI as System Clock

  // 5. Wait until the hardware registers confirm HSI is actively driving the system
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI);

  // 6. Set core dividers (AHB, APB1, APB2 to divide-by-1)
  RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);

  // 7. Manually initialize the base HAL tick mechanism to clear out errors
  HAL_InitTick(TICK_INT_PRIORITY);
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : PD12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_Start_UART_task */
/**
  * @brief  Function implementing the UART_task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Start_UART_task */
void Start_UART_task(void *argument)
{/*
	  ADC1->SR &= ~(1 << 5);  // Clear OVR (Overrun) flag bit
	  ADC1->SR &= ~(1 << 1);  // Clear EOC (End of Conversion) flag bit
	  ADC1->CR2 |= (1 << 1);  // Set CONT = 1 (Continuous Conversion Mode)
	  // 🚀 Start the continuous ADC background conversions safely now!
	  ADC1->CR2 |= (1 << 30); // SWSTART: Fire up the background conversion engine
*/
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {/*
	  uint16_t sample = ADC_READING_BUF;
	  int length = sprintf(tx_buf,"ADC_LIVEreadind =%d\r\n",sample);
	  	DMA1_Stream6 -> NDTR = length;
	  	DMA1_Stream6 -> CR |= (1 << 0);

	  	osThreadFlagsWait(0x01,osFlagsWaitAny,osWaitForever);


*/
    osDelay(500);
  }
  /* USER CODE END 5 */
}
uint32_t last_read_index = 0;
char command_buf[64];
uint8_t i;
void start_PrintToMinicom_Task(void * argument){
	 DMA1_Stream5->NDTR = 64;
	 DMA1_Stream5->CR |= (1 << 0); // Re-ensure stream is enabled
for(;;){
	osThreadFlagsWait(0x02,osFlagsWaitAny,osWaitForever);
	i=0;
	uint8_t current_index = 64 - DMA1_Stream5->NDTR;

	while (last_read_index != current_index){
	command_buf[i++] = DMA_UART_RING_BUF[last_read_index];
	last_read_index = (last_read_index +1) % 64;


	if((i+1) > 64){

		break;
		}
	 }
	command_buf[i] = '\0';

	 // 4. 🔤 STRING COMPARISON: Execute commands based on what you typed in Minicom
	    if (strcmp(command_buf, "LED_ON\r\n") == 0 || strcmp(command_buf, "LED_ON\r") == 0)
	    {
	        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET); // Turn green LED ON! [2]
	    }
	    else if (strcmp(command_buf, "LED_OFF\r\n") == 0 || strcmp(command_buf, "LED_OFF\r") == 0)
	    {
	        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET); // Turn green LED OFF! [2]
	    }

	}
}
void StartBlinkLed_Task(void *argument){
	while(1){/*
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
		osDelay(500);
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
	*/	osDelay(500);
	}
}
/* USER CODE BEGIN 4 */
// 🚀 THE FIX: Maps the missing TIM6 interrupt vector to prevent Default_Handler traps
/* USER CODE BEGIN 4 */
// 1. Tell the compiler that the official hidden Timer 6 handle structure exists
extern TIM_HandleTypeDef htim6;

// 2. 🚀 THE FIX: Provide the exact TIM6 interrupt vector handler wrapper
void TIM6_DAC_IRQHandler(void)
{
    // Pass the correct Timer handle address pointer to clean up timer flags
    HAL_TIM_IRQHandler(&htim6);
}


/* USER CODE END 4 */

void DMA1_Stream6_IRQHandler(void){
	if(DMA1->HISR & (1 << 21)){
		DMA1->HIFCR |= (1 << 21);
	}
	if (UART_taskHandle != NULL){
	osThreadFlagsSet(UART_taskHandle,0X01);
	}
}
void USART2_IRQHandler(void){
	if(USART2->SR & (1 << 4)){
		(void)USART2->SR;
		(void)USART2->DR;

		if(Print_TaskHandle != NULL){
			osThreadFlagsSet(Print_TaskHandle,0x02);
		}
	}
}
/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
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
#ifdef USE_FULL_ASSERT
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
