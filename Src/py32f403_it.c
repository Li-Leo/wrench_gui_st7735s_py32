/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "py32f403_it.h"
#include "uart_handle.h"

extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern DMA_HandleTypeDef hdma_usart3_rx;
extern DMA_HandleTypeDef hdma_usart3_tx;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;

/**
  * @brief   This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
  HAL_IncTick();
}

void DMA1_Channel1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(huart1.hdmatx);
    __HAL_DMA_ENABLE(huart1.hdmatx);
}

/**
  * @brief This function handles DMA1 channel3 global interrupt.
  */
void DMA1_Channel2_IRQHandler(void)
{

    HAL_DMA_IRQHandler(huart1.hdmarx);
    __HAL_DMA_ENABLE(huart1.hdmarx);
    if (HAL_UART_Receive_DMA(&huart1, (uint8_t *)aRxBuffer1, 12) != HAL_OK){
    }
//    __HAL_DMA_ENABLE(huart1.hdmarx);
//    __HAL_DMA_ENABLE_IT(huart1.hdmarx, (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE));
//    __HAL_DMA_CLEAR_FLAG(huart1.hdmarx, (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE));
}

/**
  * @brief This function handles DMA1 channel4 global interrupt.
  */
void DMA1_Channel3_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel4_IRQn 0 */

  /* USER CODE END DMA1_Channel4_IRQn 0 */
  HAL_DMA_IRQHandler(huart3.hdmatx);
  /* USER CODE BEGIN DMA1_Channel4_IRQn 1 */
    __HAL_DMA_ENABLE(huart3.hdmatx);

  /* USER CODE END DMA1_Channel4_IRQn 1 */
}

void DMA1_Channel4_IRQHandler(void)
{
    HAL_DMA_IRQHandler(huart3.hdmarx);

    // if (HAL_UART_Receive_DMA(&huart3, (uint8_t *)aRxBuffer3, 12) != HAL_OK){
    // }    
//    __HAL_DMA_ENABLE(huart3.hdmarx);
//    __HAL_DMA_ENABLE_IT(huart3.hdmarx, (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE));
//    __HAL_DMA_CLEAR_FLAG(huart3.hdmarx, (DMA_IT_TC | DMA_IT_HT | DMA_IT_TE));
    // rrrrffffff++;
}

void USART1_IRQHandler(void)
{
   HAL_UART_IRQHandler(&huart1);
}

/**
  * @brief This function handles USART3 global interrupt.
  */
void USART3_IRQHandler(void)
{
  /* USER CODE BEGIN USART3_IRQn 0 */
  hal_uart3_idle_callback();
  /* USER CODE END USART3_IRQn 0 */
   HAL_UART_IRQHandler(&huart3);
  /* USER CODE BEGIN USART3_IRQn 1 */

  /* USER CODE END USART3_IRQn 1 */
}

