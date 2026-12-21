//
// Created by Administrator on 2026/12/16.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H

#include "stm32f1xx_hal.h"

/* STM32F103xB 页大小 1KB；按 word(4 字节) 计数时的单页上限 */
#define STM32FLASH_PAGE_SIZE   1024U
#define STM32FLASH_PAGE_WORDS  (STM32FLASH_PAGE_SIZE / 4U)

uint32_t Stm32flash_Readword(uint32_t Address);
uint16_t Stm32flash_Readhalfword(uint32_t Address);
uint8_t Stm32flash_Readbyte(uint32_t Address);

/* length / word_count 均为 uint32_t 字个数，不是字节数 */
void Stm32flash_ReadData(uint32_t addr, uint32_t *pData, uint32_t word_count);
HAL_StatusTypeDef Stm32flash_EraseAllPage(uint32_t addr);
HAL_StatusTypeDef Stm32flash_WritePage(uint32_t address, uint32_t *pData, uint32_t word_count);
#endif //STM32_FINGERPRINT_PASSWORD_LOCK_STM32FLASH_DRV_H
