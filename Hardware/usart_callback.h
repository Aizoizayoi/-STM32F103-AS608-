//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_USART_CALLBACK_H
#define CUBEMX_TEMP_USART_CALLBACK_H


#include <stdint.h>

void USART1_ErrorCallback(void);
void USART2_ErrorCallback(void);
void USART1_RxEventCallback(uint16_t size);
void USART2_RxEventCallback(uint16_t size);
void AS608_GPIO_EXIT_Callback(void);
void PCF8574_GPIO_EXTI_Callback(void);



#endif //CUBEMX_TEMP_USART_CALLBACK_H
