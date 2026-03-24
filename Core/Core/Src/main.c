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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Định nghĩa chân TRIG của cảm biến siêu âm (Ultrasonic) */
#define TRIG_PIN GPIO_PIN_9
#define TRIG_PORT GPIOA

/* Định nghĩa chân ECHO của cảm biến siêu âm (Ultrasonic) */
#define ECHO_PIN GPIO_PIN_8
#define ECHO_PORT GPIOA

/* Định nghĩa chân LED báo hiệu dùng cho test xem phát hiện vật cản gần */
//#define LED_PIN GPIO_PIN_12
//#define LED_PORT GPIOB
//
//#define light_PIN GPIO_PIN_6
//#define light_PORT GPIOB
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim4;

UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */

//uint32_t varRes = 0;
uint32_t pwmVal = 0;

float Distance  = 100;  // cm, đo khoảng cách của ultrasonic
uint16_t servo_pwm_value = 750; // Giá trị CCR hiện tại của servo (khởi tạo ở giữa)

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM4_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// IN1, IN2 2 bánh bên trái; IN3, IN4 2 bánh bên phải
void Motor_Stop() {
    HAL_GPIO_WritePin(GPIOA, IN1_Pin, GPIO_PIN_RESET); //IN1
    HAL_GPIO_WritePin(GPIOA, IN2_Pin, GPIO_PIN_RESET); //IN2
    HAL_GPIO_WritePin(GPIOA, IN3_Pin, GPIO_PIN_RESET); //IN3
    HAL_GPIO_WritePin(GPIOA, IN4_Pin, GPIO_PIN_RESET); //IN4
}

void Motor_Forward() {
	Set_Speed_Left(60);
	Set_Speed_Right(65);
	HAL_GPIO_WritePin(GPIOA, IN1_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOA, IN2_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA, IN3_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOA, IN4_Pin, GPIO_PIN_SET);
}

void Motor_Backward() {
	Set_Speed_Left(60);
	Set_Speed_Right(60);
    HAL_GPIO_WritePin(GPIOA, IN1_Pin, 0);
    HAL_GPIO_WritePin(GPIOA, IN2_Pin, 1);
    HAL_GPIO_WritePin(GPIOA, IN3_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, IN4_Pin, GPIO_PIN_RESET);
}

void Motor_Left() {
	Set_Speed_Left(50);
	Set_Speed_Right(30);
    HAL_GPIO_WritePin(GPIOA, IN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, IN2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, IN3_Pin, 1);
    HAL_GPIO_WritePin(GPIOA, IN4_Pin, GPIO_PIN_RESET);
}

void Motor_Right() {
	Set_Speed_Left(30);
	Set_Speed_Right(50);
    HAL_GPIO_WritePin(GPIOA, IN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, IN2_Pin, 1);
    HAL_GPIO_WritePin(GPIOA, IN3_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, IN4_Pin, GPIO_PIN_SET);
}

void check_Sensor(int checkSensor){

	switch (checkSensor){
	case 0:
		Motor_Stop();
		break;
	case 1:
		Motor_Forward();
		break;
	case 2:
		Motor_Backward();
		break;
	case 3:
		Motor_Right();
		break;
	case 4:
		Motor_Left();
		break;
	default:
		Motor_Stop();
		break;
	}
}

// HÀM PHỤC VỤ CHO ĐIỀU KHIỂN TỐC ĐỘ
void Set_Speed_Left(uint8_t speed_Percentage) {
    if (speed_Percentage > 100){
    	speed_Percentage = 100;
    }
    uint16_t pulse = speed_Percentage * 10;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pulse); // ENA
}

void Set_Speed_Right(uint8_t speed_Percentage) {
    if (speed_Percentage > 100){
    	speed_Percentage = 100;
    }
    uint16_t pulse = speed_Percentage * 10;
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pulse); // ENB
}

// uart

char dataSend[5];
char dataReceive;
HAL_StatusTypeDef status;
int statusSensorNow = 0;

int strToInt(char strData){
	return (int)strData - 48;
}

void delayMotor(int ms, int control)
{
    for(int i = 0; i < ms; i++)
    {
        htim3.Instance->CNT = 0;
        HAL_TIM_Base_Start(&htim3);
        while(htim3.Instance->CNT < 999){
        	check_Sensor(control);
        }
        HAL_TIM_Base_Stop(&htim3);
    }
}

void delayLight(int ms, int sta)
{
	HAL_GPIO_WritePin(GPIOB, light_Pin, sta);
    for(int i = 0; i < ms; i++)
    {
        htim3.Instance->CNT = 0;
        HAL_TIM_Base_Start(&htim3);
        while(htim3.Instance->CNT < 999){
        }
        HAL_TIM_Base_Stop(&htim3);
    }
}


void delayTimer(int ms)
{
    for(int i = 0; i < ms; i++)
    {
        htim3.Instance->CNT = 0;
        HAL_TIM_Base_Start(&htim3);
        while(htim3.Instance->CNT < 999){
        }
        HAL_TIM_Base_Stop(&htim3);
    }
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
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM4_Init();
  MX_USART3_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

  // ULTRASONIC
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
  HAL_TIM_Base_Start(&htim1);
  HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);  // pull the TRIG pin low

  // UART

  //HAL_UART_Receive_IT(&huart3,(uint8_t *)&dataReceive, 1);

  Set_Speed_Left(80);
  Set_Speed_Right(80);
  check_Sensor(0);

  // led
  HAL_GPIO_WritePin(GPIOB, light_Pin, 0);
  HAL_Delay(100);
  HAL_GPIO_WritePin(GPIOB, light_Pin, 1);
  HAL_Delay(100);
  HAL_GPIO_WritePin(GPIOB, light_Pin, 0);
  int check_led = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

	  status = HAL_UART_Receive(&huart3, (uint8_t *)&dataReceive, 1, 5);
	  if(status == HAL_OK){

		  char str[2];
		  str[0] = dataReceive;

		  statusSensorNow = strToInt(str[0]);

		  if(statusSensorNow < 5){
			  delayMotor(10, statusSensorNow);
		  }

		  statusSensorNow = 0;

	  }
	  scanServo();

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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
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

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 72-1;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 72-1;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1023;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 7;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 1000;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 143;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 9999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 9600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, IN1_Pin|IN2_Pin|IN3_Pin|IN4_Pin
                          |GPIO_PIN_9, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, led_Pin|light_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : IN1_Pin IN2_Pin IN3_Pin IN4_Pin
                           PA9 */
  GPIO_InitStruct.Pin = IN1_Pin|IN2_Pin|IN3_Pin|IN4_Pin
                          |GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : led_Pin light_Pin */
  GPIO_InitStruct.Pin = led_Pin|light_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
// Hàm đo khoảng cách bằng cảm biến siêu âm HC-SR04
// - Kích tín hiệu TRIG trong 10 us để bắt đầu đo
// - Đo thời gian ECHO ở mức HIGH dùng timer TIM1
// - Tính khoảng cách dựa trên thời gian và tốc độ âm thanh (0.034 cm/us)
void measureDistance(void) {
    uint32_t pMillis_local;
    uint32_t Value1_local = 0;
    uint32_t Value2_local = 0;

    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);   // Kích xung TRIG HIGH
    __HAL_TIM_SET_COUNTER(&htim1, 0);                       // Reset bộ đếm timer
    while (__HAL_TIM_GET_COUNTER (&htim1) < 10);            // Đợi 10 us
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET); // Đặt TRIG LOW

    pMillis_local = HAL_GetTick();
    // Đợi ECHO chuyển từ LOW sang HIGH hoặc timeout 10ms
    while (!(HAL_GPIO_ReadPin (ECHO_PORT, ECHO_PIN)) && pMillis_local + 10 > HAL_GetTick());
    Value1_local = __HAL_TIM_GET_COUNTER (&htim1);          // Thời điểm ECHO bắt đầu HIGH

    pMillis_local = HAL_GetTick();
    // Đợi ECHO chuyển từ HIGH sang LOW hoặc timeout 50ms
    while ((HAL_GPIO_ReadPin (ECHO_PORT, ECHO_PIN)) && pMillis_local + 50 > HAL_GetTick());
    Value2_local = __HAL_TIM_GET_COUNTER (&htim1);          // Thời điểm ECHO kết thúc HIGH

    // Tính khoảng cách = (thời gian ECHO HIGH) * tốc độ âm thanh / 2 (cm)
    Distance = (Value2_local - Value1_local)*0.034 / 2.0;
}

void scanServo(void) {
    static uint8_t direction = 1;       // Hướng quét: 1 - quay thuận, 0 - quay ngược
    static uint16_t pos = 250;          // Giá trị PWM servo hiện tại
    static uint32_t lastScanTime = 0;   // Thời điểm quét lần cuối
    static uint32_t lastDetectTime = 0; // Thời điểm phát hiện vật cản lần cuối
    char datane[2];
	datane[0] = '0';

    uint32_t currentTime = HAL_GetTick();

    // tốc độ servo mỗi 30 ms
    if (currentTime - lastScanTime >= 30) {
        lastScanTime = currentTime;

        htim4.Instance->CCR4 = pos;  // Gán giá trị PWM servo
        servo_pwm_value = pos;

        Distance = 100;
        measureDistance();           // Đo khoảng cách hiện tại

        // Nếu khoảng cách nhỏ hơn 15 cm và đã đủ 2s kể từ lần phát hiện trước
        if (Distance < 10 && (currentTime - lastDetectTime > 2000)) {
            lastDetectTime = currentTime;
            datane[0] = '1';
            HAL_UART_Transmit(&huart3,datane, 1, 10);
            delayMotor(10, 0);
            blinkLED(2, 50);          // Nháy LED 2 lần báo vật cản
            delayMotor(150, 2);
            delayMotor(2, 0);
        }

        // Thay đổi góc servo theo hướng quét
        if (direction) {
            pos += 10;
            if (pos >= 1200) direction = 0;  // Đổi chiều khi đến giới hạn
        } else {
            pos -= 10;
            if (pos <= 300) direction = 1;   // Đổi chiều khi đến giới hạn
        }
    }
}

// Hàm nháy LED báo hiệu
// - times: số lần nháy
// - delay_ms: thời gian sáng/tắt của LED (ms)
// Hàm sử dụng HAL_Delay nên có thể gây chặn chương trình khi chạy
void blinkLED(uint8_t times, uint16_t delay_ms) {
    for (int i = 0; i < times; i++) {
    	HAL_GPIO_WritePin(GPIOB, led_Pin, GPIO_PIN_SET);  // Bật LED
        delayTimer(delay_ms);
        HAL_GPIO_WritePin(GPIOB, led_Pin, GPIO_PIN_RESET); // Tắt LED
        delayTimer(delay_ms);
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
