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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "emg_fft.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 1. Adquisición: 40 muestras por mitad del DMA, equivalentes a 20 ms. */
/* PA0 = EMG, PA8 = buzzer activo alto. */
#define REPOSO_MV      1000U
#define INCREMENTO_MV   200U
#define UMBRAL_MV      (REPOSO_MV + INCREMENTO_MV)
#define MUESTREO_HZ    EMG_SAMPLE_RATE_HZ
#define VENTANA_MS      300U
#define ADC_MAX        4095U
#define SAMPLES_PER_BLOCK (MUESTREO_HZ / 50U)
#define TOTAL_BUFFER_SIZE (2U * SAMPLES_PER_BLOCK)
#define BLOQUES_VENTANA   (VENTANA_MS / 20U)
#define FILTER_ALPHA       0.70f
#define MEDIA_N            100U    /* 50 ms de EMG rectificada a 2 kHz. */
#define FFT_HEADER_BYTES   20U
#define FFT_FRAME_BYTES    (FFT_HEADER_BYTES + 8U * FFT_SIZE + 4U * FFT_BINS + 2U)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

UART_HandleTypeDef hlpuart1;
UART_HandleTypeDef husart1;

TIM_HandleTypeDef htim6;

/* USER CODE BEGIN PV */
/* Variables para Window > Show View > Live Expressions. */
volatile uint32_t adcEMG = 0U;
volatile float voltajeEMG = 0.0f;
volatile uint32_t voltajeEMG_mV = 0U;
volatile float voltajeFiltrado = 0.0f;
volatile float voltajeMediaMovil = 0.0f; /* FIR de dos muestras, en V. */
volatile float mediaMovil = 0.0f;        /* Envolvente de 100 muestras, en V. */
volatile float umbralEMG = UMBRAL_MV / 1000.0f;
volatile float voltaje_pico = 0.0f;
volatile float voltaje_min = 0.0f;
volatile float voltaje_pp = 0.0f;
volatile uint32_t contraccion_detectada = 0U;
volatile uint32_t estadoBuzzer = 0U;
volatile uint32_t conversionCorrecta = 0U;
volatile HAL_StatusTypeDef estadoADC = HAL_OK;
volatile uint32_t errorADC = 0U;
volatile uint32_t etapaInicializacion = 0U;
volatile uint32_t vref_mV = 0U;
volatile uint32_t muestrasADC = 0U;
volatile uint32_t bloquesADC = 0U;
volatile uint32_t pico20_mV = 0U;
volatile uint32_t bloquesSinEnviar = 0U;
volatile uint32_t erroresUART = 0U;
volatile uint32_t tramasLabVIEW = 0U;
volatile uint32_t bloquesLabVIEWOmitidos = 0U;

/* 0: LabVIEW; 1: terminal; 2: tramas binarias FFT para MATLAB. */
volatile uint32_t modoUART = 1U;

/* DMA circular: primera mitad y segunda mitad (40 muestras cada una). */
volatile uint16_t adc_dma_buffer[TOTAL_BUFFER_SIZE] __attribute__((aligned(4)));

static uint16_t minimoVentana = ADC_MAX;
static uint16_t maximoVentana = 0U;
static uint32_t bloquesVentana = 0U;
static float escala_v;
static float filtro;
static float muestraAnterior;
static float reposoCuentas;
static uint16_t magnitudes[MEDIA_N];
static uint32_t sumaMedia, indiceMedia, cantidadMedia;
static uint32_t ultimaFFTEnviada;
static uint8_t tramaFFT[FFT_FRAME_BYTES];
/* Cuatro dígitos (hasta 3700 mV) y CR/LF. USART1 usa este búfer hasta TC. */
static uint8_t lineaLabVIEW[6];
static volatile uint32_t labviewTxActivo;
static volatile uint32_t ultimoBloqueTick;
static volatile uint32_t bloquePendiente;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_LPUART1_UART_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_TIM6_Init(void);
/* USER CODE BEGIN PFP */
static void ADC_Channel(uint32_t channel, uint32_t sample_time);
static void ADC_MedirReferencia(void);
static void ProcesarBloque(uint32_t inicio);
static void UART_EnviarDatos(void);
static void LabVIEW_EnviarPico(uint32_t pico_mV);
static void UART_LeerModo(void);
static void UART_EnviarEspectro(void);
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
  etapaInicializacion = 1U;
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_LPUART1_UART_Init();
  MX_TIM6_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  /* 2. Medir VREFINT para convertir cuentas del ADC a voltios. */
  etapaInicializacion = 2U;
  /* Medir VREFINT por polling antes de arrancar el TIM6 y el DMA. */
  ADC_InitTypeDef configuracionEMG = hadc1.Init;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  estadoADC = HAL_ADC_Init(&hadc1);
  if (estadoADC != HAL_OK) Error_Handler();
  estadoADC = HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
  if (estadoADC != HAL_OK) Error_Handler();
  ADC_MedirReferencia();

  etapaInicializacion = 3U;
  /* Restaurar la configuracion de ADC1 generada por STM32CubeMX. */
  hadc1.Init = configuracionEMG;
  estadoADC = HAL_ADC_Init(&hadc1);
  if (estadoADC != HAL_OK) Error_Handler();
  ADC_Channel(ADC_CHANNEL_1, ADC_SAMPLETIME_92CYCLES_5);
  reposoCuentas = (REPOSO_MV / 1000.0f) / escala_v;
  EMG_FFT_Init(escala_v);
  __HAL_DBGMCU_FREEZE_TIM6();

  /* 3. Armar DMA y arrancar TIM6, que dispara el ADC a 2000 Hz.
   * Frecuencia: 16 MHz / (15 + 1) / (499 + 1). */
  etapaInicializacion = 4U;
  estadoADC = HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buffer, TOTAL_BUFFER_SIZE);
  if (estadoADC != HAL_OK) Error_Handler();

  ultimoBloqueTick = HAL_GetTick();
  if (HAL_TIM_Base_Start(&htim6) != HAL_OK)
      Error_Handler();
  etapaInicializacion = 5U;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* 4. Atender el puerto y calcular la FFT fuera de la interrupción DMA. */
    UART_LeerModo();
    if (bloquePendiente != 0U)
      UART_EnviarDatos();

    EMG_FFT_Process();
    if (modoUART == 2U && fftActualizaciones != ultimaFFTEnviada)
    {
      UART_EnviarEspectro();
      ultimaFFTEnviada = fftActualizaciones;
    }

    uint32_t ultimo = ultimoBloqueTick;
    if ((HAL_GetTick() - ultimo) > 100U)
    {
      estadoADC = HAL_TIMEOUT;
      Error_Handler();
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_92CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{

  /* USER CODE BEGIN LPUART1_Init 0 */

  /* USER CODE END LPUART1_Init 0 */

  /* USER CODE BEGIN LPUART1_Init 1 */

  /* USER CODE END LPUART1_Init 1 */
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 15;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 499;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/** USART1 transmite únicamente por PA9 (D8) al adaptador de LabVIEW. */
static void MX_USART1_UART_Init(void)
{
  /* USER CODE BEGIN USART1_Init 0 */
  /* USER CODE END USART1_Init 0 */
  /* USER CODE BEGIN USART1_Init 1 */
  /* USER CODE END USART1_Init 1 */
  husart1.Instance = USART1;
  husart1.Init.BaudRate = 115200;
  husart1.Init.WordLength = UART_WORDLENGTH_8B;
  husart1.Init.StopBits = UART_STOPBITS_1;
  husart1.Init.Parity = UART_PARITY_NONE;
  husart1.Init.Mode = UART_MODE_TX;
  husart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  husart1.Init.OverSampling = UART_OVERSAMPLING_16;
  husart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  husart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  husart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&husart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */
  /* USER CODE END USART1_Init 2 */
}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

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
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* 5. Interrupciones del DMA (video 5). Se procesa la mitad lista mientras
 * el DMA escribe en la otra. */
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        ProcesarBloque(0U);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
        ProcesarBloque(SAMPLES_PER_BLOCK);
}

void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        errorADC = HAL_ADC_GetError(hadc);
        estadoADC = HAL_ERROR;
        Error_Handler();
    }
}

/* 6. Filtrar muestra a muestra y conservar el estado entre bloques. */
static void ProcesarBloque(uint32_t inicio)
{
    uint16_t picoBloque = 0U;
    uint16_t muestra = 0U;
    float fir = 0.0f;
    float envolvente = 0.0f;

    for (uint32_t i = 0U; i < SAMPLES_PER_BLOCK; ++i)
    {
        muestra = adc_dma_buffer[inicio + i];

        if (muestra < minimoVentana) minimoVentana = muestra;
        if (muestra > maximoVentana) maximoVentana = muestra;
        if (muestra > picoBloque) picoBloque = muestra;

        /* IIR: y[n] = 0,70 x[n] + 0,30 y[n-1]. La variable filtro guarda
         * la salida anterior. La primera lectura inicializa ambos filtros. */
        if (muestrasADC == 0U && i == 0U && bloquesADC == 0U)
        {
            filtro = (float)muestra;
            muestraAnterior = (float)muestra;
        }
        filtro += FILTER_ALPHA * ((float)muestra - filtro);

        /* FIR: z[n] = (x[n] + x[n-1]) / 2. El FIR y el IIR reciben
         * la misma muestra cruda para poder comparar sus salidas. */
        fir = 0.5f * ((float)muestra + muestraAnterior);
        muestraAnterior = (float)muestra;

        /* Envolvente: rectificar el IIR respecto a 1 V y promediar 100
         * muestras. Se resta la más antigua y se añade la nueva. Al arrancar
         * se divide por la cantidad de muestras disponibles. */
        float centrada = filtro - reposoCuentas;
        uint16_t magnitud = (uint16_t)((centrada < 0.0f ? -centrada : centrada) + 0.5f);
        sumaMedia -= magnitudes[indiceMedia];
        magnitudes[indiceMedia] = magnitud;
        sumaMedia += magnitud;
        if (++indiceMedia == MEDIA_N) indiceMedia = 0U;
        if (cantidadMedia < MEDIA_N) ++cantidadMedia;
        envolvente = (float)sumaMedia / cantidadMedia;

        /* Guardar las cuatro señales del mismo instante. La FFT usa el ADC. */
        EMG_FFT_Muestra datos = {muestra, (uint16_t)(filtro + 0.5f),
                                 (uint16_t)(fir + 0.5f), (uint16_t)(envolvente + 0.5f)};
        EMG_FFT_PushSample(datos, muestrasADC + i);
    }

    adcEMG = muestra;
    voltajeEMG = muestra * escala_v;
    voltajeEMG_mV = ((uint32_t)muestra * vref_mV + ADC_MAX / 2U) / ADC_MAX;
    voltajeFiltrado = filtro * escala_v;
    voltajeMediaMovil = fir * escala_v;
    mediaMovil = envolvente * escala_v;
    pico20_mV = ((uint32_t)picoBloque * vref_mV + ADC_MAX / 2U) / ADC_MAX;
    muestrasADC += SAMPLES_PER_BLOCK;
    bloquesADC++;
    conversionCorrecta = 1U;
    estadoADC = HAL_OK;

    /* Ventana fija de 600 muestras (300 ms), con el umbral original. */
    if (++bloquesVentana == BLOQUES_VENTANA)
    {
        voltaje_min = minimoVentana * escala_v;
        voltaje_pico = maximoVentana * escala_v;
        voltaje_pp = voltaje_pico - voltaje_min;
        contraccion_detectada = voltaje_pico > umbralEMG ? 1U : 0U;
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8,
                          contraccion_detectada ? GPIO_PIN_SET : GPIO_PIN_RESET);
        estadoBuzzer = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_8) == GPIO_PIN_SET ? 1U : 0U;
        minimoVentana = ADC_MAX;
        maximoVentana = 0U;
        bloquesVentana = 0U;
    }

    /* USART1 emite un pico por bloque, incluso si LPUART1 envía una FFT. */
    LabVIEW_EnviarPico(pico20_mV);
    ultimoBloqueTick = HAL_GetTick();
    if (modoUART != 2U)
    {
        if (bloquePendiente != 0U)
            bloquesSinEnviar++;
        bloquePendiente = 1U;
    }
}

/* 7. Salida LabVIEW por USART1. Cada línea contiene el pico del bloque
 * en mV y un CR/LF. La IRQ de USART1 vacía el búfer en segundo plano. */
static void LabVIEW_EnviarPico(uint32_t pico_mV)
{
    if (labviewTxActivo != 0U)
    {
        ++bloquesLabVIEWOmitidos;
        return;
    }

    unsigned inicio = sizeof lineaLabVIEW - 2U;
    lineaLabVIEW[inicio] = '\r';
    lineaLabVIEW[inicio + 1U] = '\n';
    do
    {
        lineaLabVIEW[--inicio] = (uint8_t)('0' + pico_mV % 10U);
        pico_mV /= 10U;
    } while (pico_mV != 0U);

    /* Liberar el búfer solo cuando HAL termine la IRQ de transmisión. */
    labviewTxActivo = 1U;
    if (HAL_UART_Transmit_IT(&husart1, lineaLabVIEW + inicio,
                            (uint16_t)(sizeof lineaLabVIEW - inicio)) != HAL_OK)
    {
        labviewTxActivo = 0U;
        ++bloquesLabVIEWOmitidos;
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        ++tramasLabVIEW;
        labviewTxActivo = 0U;
    }
}

/* Modos de texto del ST-LINK: pico anterior (0) y terminal (1). */
static void UART_EnviarDatos(void)
{
    uint32_t raw, mv, filtrado, fir, env, pico, buzzer, modo;
    char linea[180];

    /* Copia coherente de variables del ultimo bloque. */
    __disable_irq();
    raw = adcEMG;
    mv = voltajeEMG_mV;
    filtrado = (uint32_t)(voltajeFiltrado * 1000.0f + 0.5f);
    fir = (uint32_t)(voltajeMediaMovil * 1000.0f + 0.5f);
    env = (uint32_t)(mediaMovil * 1000.0f + 0.5f);
    pico = pico20_mV;
    buzzer = estadoBuzzer;
    modo = modoUART;
    bloquePendiente = 0U;
    __enable_irq();

    if (modo == 2U) return;

    int n;
    if (modo == 0U)
        n = snprintf(linea, sizeof linea, "%lu\r\n", (unsigned long)pico);
    else
        n = snprintf(linea, sizeof linea,
                     "ADC:%lu | V:%lu mV | IIR:%lu mV | FIR:%lu mV | ENV:%lu mV | Pico:%lu mV | Buzzer:%s | FFT:%lu Hz\r\n",
                     (unsigned long)raw, (unsigned long)mv, (unsigned long)filtrado,
                     (unsigned long)fir, (unsigned long)env, (unsigned long)pico, buzzer ? "ON" : "OFF",
                     (unsigned long)(frecuenciaDominanteHz + 0.5f));
    if (n > 0 && n < (int)sizeof linea)
    {
        /* La transmision bloquea el main, pero no el timer, ADC ni DMA. */
        if (HAL_UART_Transmit(&hlpuart1, (uint8_t *)linea, (uint16_t)n, 15U) != HAL_OK)
            erroresUART++;
    }
}

/* MATLAB selecciona el modo enviando el caracter ASCII 2 al VCP. */
static void UART_LeerModo(void)
{
    if (__HAL_UART_GET_FLAG(&hlpuart1, UART_FLAG_RXNE) != RESET)
    {
        uint8_t opcion;
        if (HAL_UART_Receive(&hlpuart1, &opcion, 1U, 0U) == HAL_OK &&
            opcion >= '0' && opcion <= '2')
        {
            modoUART = opcion - '0';
            if (modoUART == 2U)
                ultimaFFTEnviada = fftActualizaciones;
        }
    }
}

static void Escribir16(uint8_t *p, uint16_t valor)
{
    p[0] = (uint8_t)valor;
    p[1] = (uint8_t)(valor >> 8);
}

static void Escribir32(uint8_t *p, uint32_t valor)
{
    Escribir16(p, (uint16_t)valor);
    Escribir16(p + 2, (uint16_t)(valor >> 16));
}

static uint16_t CRC16(const uint8_t *datos, uint32_t longitud)
{
    uint16_t crc = 0xFFFFU;
    for (uint32_t i = 0U; i < longitud; ++i)
    {
        crc ^= (uint16_t)datos[i] << 8;
        for (uint32_t bit = 0U; bit < 8U; ++bit)
            crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000U) ? 0x1021U : 0U));
    }
    return crc;
}

/* 8. Modo MATLAB (2): transmitir 256 grupos de muestras y sus 129
 * magnitudes. El índice marca saltos y el CRC valida la trama. */
static void UART_EnviarEspectro(void)
{
    /* Encabezado EMG2 y datos little-endian, CRC-16/CCITT-FALSE al final. */
    tramaFFT[0] = 'E'; tramaFFT[1] = 'M'; tramaFFT[2] = 'G'; tramaFFT[3] = '2';
    Escribir32(tramaFFT + 4, fftActualizaciones);
    Escribir32(tramaFFT + 8, fftIndiceInicial);
    Escribir16(tramaFFT + 12, MUESTREO_HZ);
    Escribir16(tramaFFT + 14, FFT_SIZE);
    Escribir16(tramaFFT + 16, (uint16_t)vref_mV);
    Escribir16(tramaFFT + 18, 0U); /* Reservado. */
    uint8_t *p = tramaFFT + FFT_HEADER_BYTES;
    for (uint32_t i = 0U; i < FFT_SIZE; ++i)
    {
        Escribir16(p, fftMuestras[i].adc);
        Escribir16(p + 2, fftMuestras[i].iir);
        Escribir16(p + 4, fftMuestras[i].fir);
        Escribir16(p + 6, fftMuestras[i].envolvente);
        p += 8;
    }
    /* Transportar las magnitudes como microvoltios pico enteros. */
    for (uint32_t i = 0U; i < FFT_BINS; ++i)
    {
        Escribir32(p, (uint32_t)(1000000.0f * fftMagnitud[i] + 0.5f));
        p += 4;
    }
    Escribir16(p, CRC16(tramaFFT, FFT_FRAME_BYTES - 2U));

    /* 2586 bytes ocupan unos 225 ms a 115200 bit/s. El ADC/DMA sigue
       adquiriendo. Las ventanas enviadas son internamente continuas, pero
       pueden existir saltos entre ellas (indice inicial en el encabezado). */
    if (HAL_UART_Transmit(&hlpuart1, tramaFFT, sizeof tramaFFT, 370U) != HAL_OK)
        erroresUART++;
}

/* Auxiliar del arranque: promediar 16 lecturas de VREFINT por polling. */
static void ADC_MedirReferencia(void)
{
    ADC_Channel(ADC_CHANNEL_VREFINT, ADC_SAMPLETIME_640CYCLES_5);
    HAL_Delay(2);
    uint32_t suma = 0U;

    for (uint32_t i = 0U; i < 16U; ++i)
    {
        estadoADC = HAL_ADC_Start(&hadc1);
        if (estadoADC != HAL_OK) Error_Handler();
        estadoADC = HAL_ADC_PollForConversion(&hadc1, 5U);
        if (estadoADC != HAL_OK) Error_Handler();
        suma += HAL_ADC_GetValue(&hadc1);
        estadoADC = HAL_ADC_Stop(&hadc1);
        if (estadoADC != HAL_OK) Error_Handler();
    }

    uint32_t vref_raw = suma / 16U;
    if (vref_raw == 0U)
    {
        estadoADC = HAL_ERROR;
        Error_Handler();
    }
    vref_mV = __HAL_ADC_CALC_VREFANALOG_VOLTAGE(vref_raw, ADC_RESOLUTION_12B);
    if (vref_mV < 2000U || vref_mV > 3700U)
    {
        estadoADC = HAL_ERROR;
        Error_Handler();
    }
    escala_v = (float)vref_mV / (1000.0f * ADC_MAX);
}

static void ADC_Channel(uint32_t channel, uint32_t sample_time)
{
    ADC_ChannelConfTypeDef cfg = {0};
    cfg.Channel = channel;
    cfg.Rank = ADC_REGULAR_RANK_1;
    cfg.SamplingTime = sample_time;
    cfg.SingleDiff = ADC_SINGLE_ENDED;
    cfg.OffsetNumber = ADC_OFFSET_NONE;
    cfg.Offset = 0;
    estadoADC = HAL_ADC_ConfigChannel(&hadc1, &cfg);
    if (estadoADC != HAL_OK) Error_Handler();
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
  if (htim6.Instance == TIM6)
    __HAL_TIM_DISABLE(&htim6);
  __HAL_RCC_GPIOA_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
  estadoBuzzer = 0U;
  contraccion_detectada = 0U;
  conversionCorrecta = 0U;
  if (estadoADC == HAL_OK)
    estadoADC = HAL_ERROR;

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
