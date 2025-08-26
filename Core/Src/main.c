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
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "NFC.h"
#include "PN532_debug.h"
#include <stdio.h>
#include "Flash.h"
#include "OLED.h"
// #include "stdbool.h"
// #include "temperature.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
uint8_t KEYNum=0;
uint8_t closedoor=0;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */


/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
char recieveData[2];
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
  // HAL_UART_Transmit_IT(&huart3,(uint8_t*)recieveData,1);
  if(recieveData[0]=='1'){
    KEYNum=4;
  }
  if(recieveData[0]=='2'){
    KEYNum=5;
    // char ble_cmd[12]="31000000001";
    // HAL_UART_Transmit(&huart3,(uint8_t*)ble_cmd,11,HAL_MAX_DELAY);
  }
  HAL_UART_Receive_DMA(&huart3,(uint8_t*)recieveData,1);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_USART3_UART_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  OLED_Init();
  //擦除扇区
  // Flash_Init();
  // DMSG("Flash Initialized\r\n");//===================

  readFlash();//===================================//////////////////
    if(ID_Length==0){
      DMSG("No Card Found\n");
  }

  HAL_UART_Receive_DMA(&huart3,(uint8_t*)recieveData,1);
  NFC_Init();//===================================////////////////////
  DMSG("NFC Initialized\n");
  OLED_ShowString(1,1," Welcome !!!");
  HAL_Delay(1000);
  OLED_ShowString(1,1,"  Smart Lock");
  OLED_ShowString(2,1,"KEY 1--> delete");
  OLED_ShowString(3,1,"KEY 2--> save");
  OLED_ShowString(4,1,"KEY 3--> scan");

  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {    
    OLED_ShowString(1,1,"  Smart Lock");
    OLED_ShowString(2,1,"KEY 1--> delete");
    OLED_ShowString(3,1,"KEY 2--> save");
    OLED_ShowString(4,1,"KEY 3--> scan");
    // HAL_UART_Receive(&huart1,(uint8_t*)recieveData,2,HAL_MAX_DELAY);
    // DMSG("%s\r\n",recieveData);
    // HAL_UART_Transmit(&huart1,(uint8_t*)recieveData,2,HAL_MAX_DELAY);
    closedoor=HAL_GPIO_ReadPin(DOOR_GPIO_Port,DOOR_Pin);

    if(KEYNum==2){//=========================/////////////////
      DMSG("KEY2 Pressed\r\n");
      OLED_Clear();
      OLED_ShowString(2,1,"KEY3 Pressed");
      LOCK_NFCSCAN();
      KEYNum=0;
    }
    if(KEYNum==1){
      DMSG("KEY1 Pressed\r\n");
      OLED_Clear();
      OLED_ShowString(2,1,"KEY2 Pressed");
      Save_ID();//-------------------------------有问题
      
      // DMSG_INT(KEYNum);
      KEYNum=0;
    }
    if(KEYNum==3){
      DMSG("KEY3 Pressed\r\n");
      OLED_Clear();
      OLED_ShowString(2,1,"KEY1 Pressed");
      ID_Delete();
      KEYNum=0;
    }
    if(KEYNum==4){
      OLED_Clear();
      OLED_ShowString(1,1,"FACE SAVE");
      OLED_ShowString(2,1,"please scan card");
      Face_Recognition();
      KEYNum=0;
    }
    if(KEYNum==5){
      char ble_cmd[12]="31000000002";
      OLED_ShowString(2,1,"Open the Lock!");
      HAL_GPIO_WritePin(LOCK_GPIO_Port,LOCK_Pin,GPIO_PIN_SET);
      HAL_Delay(2000);
      HAL_GPIO_WritePin(LOCK_GPIO_Port,LOCK_Pin,GPIO_PIN_RESET);
      HAL_UART_Transmit(&huart1,(uint8_t*)ble_cmd,11,HAL_MAX_DELAY);
      KEYNum=0;
    }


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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
  if(GPIO_Pin==KEY1_Pin){
    KEYNum=1;
  }else if(GPIO_Pin==KEY2_Pin){
    KEYNum=2;
  }
  else if(GPIO_Pin==KEY3_Pin){
    KEYNum=3;
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
  if(htim==&htim2){
    char temp[3];
    temp[0]='4';
    temp[1]=closedoor+'0';
    temp[2]='\0';
    HAL_UART_Transmit(&huart1,(uint8_t*)temp,2,HAL_MAX_DELAY);
  }
}
/* USER CODE END 4 */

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
