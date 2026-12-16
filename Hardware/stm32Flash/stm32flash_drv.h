//
// Created by Administrator on 2026/12/16.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H

#include "stm32f1xx_hal.h"

uint32_t Stm32flash_Readword(uint32_t Address);
uint16_t Stm32flash_Readhalfword(uint32_t Address);
uint8_t Stm32flash_Readbyte(uint32_t Address);
void Stm32flash_ReadData(uint32_t addr, uint32_t *pData, uint32_t length);
HAL_StatusTypeDef Stm32flash_EraseAllPage(uint32_t addr);
HAL_StatusTypeDef Stm32flash_WritePage(uint32_t address, uint32_t *pData,uint32_t word_count);
#endif //STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H
