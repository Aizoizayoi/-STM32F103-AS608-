//
// Created by Administrator on 2026/12/2.
//
//
// Created by Administrator on 2026/12/1.
//

#include "usart_callback.h"
#include "usart.h"
#include "main.h"



void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        USART1_ErrorCallback();
    }
    else if (huart->Instance == USART2)
    {
        USART2_ErrorCallback();
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{

    if (huart->Instance == USART1)
    {
        USART1_RxEventCallback(Size); // 调用 usart1.c 里的函数
    }
    else if (huart->Instance == USART2)
    {
        USART2_RxEventCallback(Size); // 调用 usart2.c 里的函数
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)
        USART2_RxEventCallback(1);
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin==AS608_INT_Pin)
    {
        AS608_GPIO_EXIT_Callback();
    }

    else if(GPIO_Pin==PCF8574_INT_Pin)
    {
        PCF8574_GPIO_EXTI_Callback();
    }
}
void PCF8574_GPIO_EXTI_Callback(void)
{
    // 暂时留空，后续再写具体处理逻辑
}