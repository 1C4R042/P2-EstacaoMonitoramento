/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Firmware principal da Estacao de Monitoramento Ambiental.
 * @details        : Monitora temperatura, umidade e luminosidade para plantas
 *                   medicinais usando a BlackPill (STM32F411CEU6) + BitDogLab v7.
 *                   Lê o sensor AHT20 via I2C e o LDR via ADC, exibe os dados
 *                   no display OLED SSD1306 e dispara alarmes visuais (LED RGB)
 *                   e sonoros (Buzzer) quando os limites configurados são
 *                   ultrapassados.
 * @author         : Ana Beatriz Barbosa Yoshida (RA 245609)
 *                   Icaro Freitas (RA 278455)
 * @date           : Abril 2026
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "aht20.h"
#include <stdio.h>
#include <math.h>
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

I2C_HandleTypeDef hi2c2;
I2C_HandleTypeDef hi2c3;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim9;

/* USER CODE BEGIN PV */

/**
 * @var adc_values
 * @brief Vetor com os valores brutos lidos pelo ADC1 de 12 bits.
 * @details Índices: [0] = LDR (luminosidade), [1] = Joystick eixo X, [2] = Joystick eixo Y.
 *          Faixa de cada elemento: 0 a 4095.
 */
uint16_t adc_values[3];

/**
 * @var luminosidade_pct
 * @brief Luminosidade convertida para percentual (0.0 a 100.0 %).
 * @details Calculada a partir de adc_values[0]: (valor / 4095.0) * 100.
 */
float luminosidade_pct;

/**
 * @var temperatura
 * @brief Temperatura ambiente medida pelo sensor AHT20, em graus Celsius.
 */
float temperatura;

/**
 * @var umidade
 * @brief Umidade relativa do ar medida pelo sensor AHT20, em percentual (0.0 a 100.0 %).
 */
float umidade;

/**
 * @var flag_leitura
 * @brief Flag setada pela ISR do TIM9 para sinalizar que uma nova leitura deve ser realizada.
 * @details Declarada como volatile para garantir que o compilador não otimize
 *          o acesso a ela, uma vez que é modificada em contexto de interrupção.
 *          Valor 1 = leitura pendente; 0 = aguardando próximo disparo.
 */
volatile uint8_t flag_leitura = 0;

/**
 * @var flag_alarme
 * @brief Indica se há algum alarme ativo (1) ou se todos os parâmetros estão normais (0).
 */
volatile uint8_t flag_alarme = 0;

/**
 * @var limite_temp_max
 * @brief Limite máximo de temperatura configurável pelo usuário, em graus Celsius.
 */
float limite_temp_max = 35.0f;

/**
 * @var limite_temp_min
 * @brief Limite mínimo de temperatura configurável pelo usuário, em graus Celsius.
 */
float limite_temp_min = 15.0f;

/**
 * @var limite_hum_max
 * @brief Limite máximo de umidade relativa configurável pelo usuário, em percentual.
 */
float limite_hum_max  = 80.0f;

/**
 * @var limite_hum_min
 * @brief Limite mínimo de umidade relativa configurável pelo usuário, em percentual.
 */
float limite_hum_min  = 40.0f;

/**
 * @var limite_luz_min
 * @brief Limite mínimo de luminosidade configurável pelo usuário, em percentual.
 */


/* float limite_luz_min  = 20.0f; <- limite certo pro código final

*/
float limite_luz_min = 20.0f;

/**
 * @var limite_luz_max
 * @brief Limite máximo de luminosidade configurável pelo usuário, em percentual.
 */
float limite_luz_max  = 80.0f;

/**
 * @var tela_atual
 * @brief Índice da tela exibida no display OLED.
 * @details 0 = Tela de Monitoramento em Tempo Real; 1 = Tela de Configuração de Limites.
 *          Alterado pelo callback de interrupção do botão do Joystick.
 */
uint8_t tela_atual = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C2_Init(void);
static void MX_I2C3_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM9_Init(void);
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
  MX_ADC1_Init();
  MX_I2C2_Init();
  MX_I2C3_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM9_Init();
  /* USER CODE BEGIN 2 */


  // Inicializa o display OLED
  ssd1306_Init();
  ssd1306_SetCursor(10, 25);
  ssd1306_WriteString("Iniciando...", Font_7x10, White);
  ssd1306_UpdateScreen();
  HAL_Delay(1000);

  // Inicializa o sensor AHT20
  AHT20_Init(&hi2c3);

  // Inicia a conversao do ADC
  HAL_ADC_Start(&hadc1);

  // Inicia o Timer 9 com interrupcao (leitura a cada 500ms)
  HAL_TIM_Base_Start_IT(&htim9);

  // Inicia PWM para LED RGB e Buzzer
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);  // LED Azul
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);  // Buzzer
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);  // LED Vermelho
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);  // LED Verde

  // Desliga LED RGB e Buzzer inicialmente
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 0);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    if (flag_leitura)
    {
      flag_leitura = 0;

      // Leitura do ADC (polling para os 3 canais)
      HAL_ADC_Start(&hadc1);
      for (int i = 0; i < 3; i++)
      {
        HAL_ADC_PollForConversion(&hadc1, 100);
        adc_values[i] = HAL_ADC_GetValue(&hadc1);
      }
      HAL_ADC_Stop(&hadc1);

      // Converte leitura do LDR para percentual (0–100 %)
      luminosidade_pct = (adc_values[0] / 4095.0f) * 100.0f;

      // Leitura do sensor de temperatura/umidade via I2C3
      AHT20_Measure(&hi2c3, &temperatura, &umidade);

      // Verifica limites e aciona alarme se necessario
      if (temperatura > limite_temp_max ||
          temperatura < limite_temp_min ||
          umidade > limite_hum_max ||
          umidade < limite_hum_min ||
          luminosidade_pct < limite_luz_min ||
          luminosidade_pct > limite_luz_max)
      {
        flag_alarme = 1;
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 800); // LED Vermelho aceso
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 500); // Buzzer ligado
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);   // LED Verde desligado
      }
      else
      {
        flag_alarme = 0;
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 0);   // LED Vermelho desligado
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 300); // LED Verde aceso
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0);   // Buzzer desligado
      }

      // Atualiza display OLED conforme tela ativa
      ssd1306_Fill(Black);

      if (tela_atual == 0)
      {
        // Tela de Monitoramento em Tempo Real
        char buf[32];
        ssd1306_SetCursor(0, 0);
        ssd1306_WriteString("== MONITOR ==", Font_7x10, White);

        sprintf(buf, "Temp: %.1f C", temperatura);
        ssd1306_SetCursor(0, 14);
        ssd1306_WriteString(buf, Font_7x10, White);

        sprintf(buf, "Umid: %.1f %%", umidade);
        ssd1306_SetCursor(0, 28);
        ssd1306_WriteString(buf, Font_7x10, White);

        sprintf(buf, "Luz:  %.0f %%", luminosidade_pct);
        ssd1306_SetCursor(0, 42);
        ssd1306_WriteString(buf, Font_7x10, White);

        if (flag_alarme)
        {
          ssd1306_SetCursor(0, 54);
          ssd1306_WriteString("!! ALARME !!", Font_7x10, White);
        }
      }
      else
      {
        // Tela de Configuracao de Limites
        char buf[32];
        ssd1306_SetCursor(0, 0);
        ssd1306_WriteString("== CONFIG ==", Font_7x10, White);

        sprintf(buf, "T: %.0f-%.0f C", limite_temp_min, limite_temp_max);
        ssd1306_SetCursor(0, 14);
        ssd1306_WriteString(buf, Font_7x10, White);

        sprintf(buf, "H: %.0f-%.0f %%", limite_hum_min, limite_hum_max);
        ssd1306_SetCursor(0, 28);
        ssd1306_WriteString(buf, Font_7x10, White);

        sprintf(buf, "L: %.0f-%.0f %%", limite_luz_min, limite_luz_max);
        ssd1306_SetCursor(0, 42);
        ssd1306_WriteString(buf, Font_7x10, White);
      }

      ssd1306_UpdateScreen();
    }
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 3;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 100000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief I2C3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C3_Init(void)
{

  /* USER CODE BEGIN I2C3_Init 0 */

  /* USER CODE END I2C3_Init 0 */

  /* USER CODE BEGIN I2C3_Init 1 */

  /* USER CODE END I2C3_Init 1 */
  hi2c3.Instance = I2C3;
  hi2c3.Init.ClockSpeed = 100000;
  hi2c3.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c3.Init.OwnAddress1 = 0;
  hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c3.Init.OwnAddress2 = 0;
  hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C3_Init 2 */

  /* USER CODE END I2C3_Init 2 */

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
  htim2.Init.Prescaler = 96-1;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 1000-1;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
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
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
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
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 96-1;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 1000-1;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM9 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM9_Init(void)
{

  /* USER CODE BEGIN TIM9_Init 0 */

  /* USER CODE END TIM9_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};

  /* USER CODE BEGIN TIM9_Init 1 */

  /* USER CODE END TIM9_Init 1 */
  htim9.Instance = TIM9;
  htim9.Init.Prescaler = 48000-1;
  htim9.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim9.Init.Period = 1000-1;
  htim9.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim9.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_Base_Init(&htim9) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim9, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM9_Init 2 */

  /* USER CODE END TIM9_Init 2 */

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
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : JOY_BTN_Pin */
  GPIO_InitStruct.Pin = JOY_BTN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(JOY_BTN_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : BTN_A_Pin BTN_B_Pin */
  GPIO_InitStruct.Pin = BTN_A_Pin|BTN_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI3_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);

  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/**
 * @brief  Callback do Timer 9 — executado a cada 500 ms pela ISR do TIM9.
 * @details Seta a flag_leitura para que o Super Loop realize a próxima
 *          aquisição de dados dos sensores (ADC e AHT20).
 * @param[in] htim Ponteiro para o handle do timer que gerou a interrupção.
 * @retval None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM9)
  {
    flag_leitura = 1;
  }
}

/**
 * @brief  Callback de interrupção externa — trata botões e joystick (EXTI).
 * @details Trata três eventos assíncronos distintos (RNF-02):
 *          - JOY_BTN_Pin: alterna a tela exibida no OLED (Monitoramento ↔ Configuração).
 *          - BTN_A_Pin: silencia o Buzzer imediatamente (alarme sonoro desligado).
 *          - BTN_B_Pin: reservado para uso futuro (ex: reset dos limites para padrão).
 * @param[in] GPIO_Pin Máscara do pino que gerou a interrupção.
 * @retval None
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == JOY_BTN_Pin)
  {
    tela_atual = (tela_atual == 0) ? 1 : 0;
  }
  if (GPIO_Pin == BTN_A_Pin)
  {
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 0); // Desliga buzzer
  }
  if (GPIO_Pin == BTN_B_Pin)
  {
    // Reservado — ex: reset de limites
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
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
