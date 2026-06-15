#include "main.h"

static void APP_SystemClockConfig(void);
uint8_t aRxBuffer1[14] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
uint8_t aRxBuffer3[14] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
int rrrrffffff = 0 ;
int main(void)
{
    HAL_Init();
    /* System clock configuration */
    APP_SystemClockConfig();
    // HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_PLLCLK, RCC_MCODIV_1);
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_SPI2_Init();
    MX_USART1_UART_Init();
    MX_USART3_UART_Init();
    if(HAL_UART_Receive_DMA(&huart1, (uint8_t *)aRxBuffer1, 12) != HAL_OK){};
    // if(HAL_UART_Receive_DMA(&huart3, (uint8_t *)aRxBuffer3, 12) != HAL_OK){};
    /* USER CODE BEGIN 2 */
    usr_main();
    printf("System initialized.\n");
    /* Infinite loop */
    while (1)
    {
    }
}
static void APP_SystemClockConfig(void)
{
    RCC_OscInitTypeDef  OscInitstruct = {0};
    RCC_ClkInitTypeDef  ClkInitstruct = {0};
    /////////////////////////////////////////////////////////////////////////////
    OscInitstruct.OscillatorType  = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSE | 
                                  RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_HSI48M;
    OscInitstruct.HSEState        = RCC_HSE_OFF;                               /* Enable HSE */
    OscInitstruct.HSEFreq         = RCC_HSE_16_32MHz;                         /* HSE working frequency range: 16M~32M */
    OscInitstruct.HSI48MState     = RCC_HSI48M_OFF;                           /* Disable HSI48M */
    OscInitstruct.HSIState        = RCC_HSI_ON;                               /* Enable HSI */
    OscInitstruct.LSEState        = RCC_LSE_OFF;                              /* Disable LSE */
    /* OscInitstruct.LSEDriver       = RCC_LSEDRIVE_HIGH; */                    /* Drive capability level: High */
    OscInitstruct.LSIState        = RCC_LSI_OFF;                              /* Disable LSI */
    OscInitstruct.PLL.PLLState    = RCC_PLL_ON;                               /* Enable PLL */
    OscInitstruct.PLL.PLLSource   = RCC_PLLSOURCE_HSI;                        /* PLL clock source: HSI */
    OscInitstruct.PLL.PLLMUL      = RCC_PLL_MUL11;                             /* PLL multiplication factor: 18 */
    /* Configure Oscillators */
    if(HAL_RCC_OscConfig(&OscInitstruct) != HAL_OK){
        APP_ErrorHandler();
    }  
    ClkInitstruct.ClockType       = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    ClkInitstruct.SYSCLKSource    = RCC_SYSCLKSOURCE_PLLCLK;              /* SYSCLK source select as PLL */
    ClkInitstruct.AHBCLKDivider   = RCC_SYSCLK_DIV2;                      /* AHB clock not divided */
    ClkInitstruct.APB1CLKDivider  = RCC_HCLK_DIV1;                        /* APB1 clock not divided */
    ClkInitstruct.APB2CLKDivider  = RCC_HCLK_DIV2;                        /* APB2 clock divided by 2 */
    /* Configure Clocks */
    if(HAL_RCC_ClockConfig(&ClkInitstruct, FLASH_LATENCY_6) != HAL_OK){
        APP_ErrorHandler();
    }
}

void APP_ErrorHandler(void)
{
    __disable_irq();
    while (1)
    {
    }
}




