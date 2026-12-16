//
// Created by Administrator on 2026/12/16.
//

#include "stm32flash_drv.h"

#include <stdio.h>



uint32_t Stm32flash_Readword(uint32_t addr)
{
    return (*(__IO uint32_t *)(addr));
}

uint16_t Stm32flash_Readhalfword(uint32_t addr)
{
    return (*(__IO uint16_t *)(addr));
}

uint8_t Stm32flash_Readbyte(uint32_t addr)
{
    return (*(__IO uint8_t *)(addr));
}

void Stm32flash_ReadData(uint32_t addr, uint32_t *pData, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
    {
        pData[i] = Stm32flash_Readword(addr+4*i);
    }
    // printf("Current password:%s\r\n",pData);
}

HAL_StatusTypeDef Stm32flash_EraseAllPage(uint32_t addr)
{
    FLASH_EraseInitTypeDef erase_init = {0};
    HAL_StatusTypeDef status = HAL_OK;
    uint32_t page_error = 0;

    status  = HAL_FLASH_Unlock();

    erase_init.PageAddress = addr;
    erase_init.NbPages = 1;
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;

    status = HAL_FLASHEx_Erase(&erase_init, &page_error);

    if (status != HAL_OK)
    {
        HAL_FLASH_Lock();
        return status;
    }
    HAL_FLASH_Lock();
    return HAL_OK;
}
HAL_StatusTypeDef Stm32flash_WritePage(uint32_t address, uint32_t *pData,uint32_t word_count)
{
    HAL_StatusTypeDef status = HAL_OK;;

    Stm32flash_EraseAllPage(address);

    status  = HAL_FLASH_Unlock();
    for (uint32_t i = 0; i < word_count; i++)
    {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,address+4*i,pData[i]);
        if (status != HAL_OK)
        {
            HAL_FLASH_Lock();
            printf("Write Page Failed.\r\n");
            return status;
        }
    }
    HAL_FLASH_Lock();
    return HAL_OK;
}

