//
// Created by AizoIzayoi on 2026/12/16.
//

#include "stm32flash_drv.h"

#include <stdio.h>


/**
 * @brief 从 stm32 flash中读取 1字的数据
 * @param addr 要读取的目标地址
 * @return  读取到的1字数据
 */
uint32_t Stm32flash_Readword(uint32_t addr)
{
    return (*(__IO uint32_t *)(addr));  //返回指定地址下的值
}

/**
 * @brief 从stm32 flash中读取半字的数据
 * @param addr 要读取的目标地址
 * @return  读取到的半字数据
 */
uint16_t Stm32flash_Readhalfword(uint32_t addr)
{
    return (*(__IO uint16_t *)(addr));
}
/**
 * @brief 从stm32 flash中读取 1比特的数据
 * @param addr 要读取的目标地址
 * @return  读取到的 1比特数据
 */
uint8_t Stm32flash_Readbyte(uint32_t addr)
{
    return (*(__IO uint8_t *)(addr));
}

/**
 * @brief 读取连续的数据
 * @param addr  要读取的数据流的起始地址
 * @param pData 接收数据的指针
 * @param word_count 连续读取的字数
 */
void Stm32flash_ReadData(uint32_t addr, uint32_t *pData, uint32_t word_count)
{
    if (pData == NULL || word_count == 0U || word_count > STM32FLASH_PAGE_WORDS)    //传入值合法性判断
        return;
    if ((addr % 4U) != 0U)  //传入的地址是否合法。
        return;

    for (uint32_t i = 0U; i < word_count; i++)
    {
        pData[i] = Stm32flash_Readword(addr + (4U * i));    //相邻地址相差一个byte，连续读字需要 +4
    }
}
/**
 * @brief stm32擦除整页
 * @param addr 要擦除的页的首地址
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Stm32flash_EraseAllPage(uint32_t addr)
{
    FLASH_EraseInitTypeDef erase_init = {0};    //FLASH 擦除结构定义
    HAL_StatusTypeDef status = HAL_OK;          //擦除结果
    uint32_t page_error = 0U;                   //擦除发生错误时，正在擦除的地址

    if ((addr % STM32FLASH_PAGE_SIZE) != 0U)    //判断地址合法性
        return HAL_ERROR;

    status  = HAL_FLASH_Unlock();   //解锁 FLASH 控制寄存器访问

    erase_init.PageAddress = addr;  //设置擦除地址
    erase_init.NbPages = 1U;    //设置要擦除的页数
    erase_init.TypeErase = FLASH_TYPEERASE_PAGES;   //设置擦除方式为页擦除

    status = HAL_FLASHEx_Erase(&erase_init, &page_error);   //擦除该页
    //擦除失败
    if (status != HAL_OK)
    {
        HAL_FLASH_Lock();       //上锁 FLASH 控制寄存器访问
        return status;
    }
    //擦除成功
    HAL_FLASH_Lock();   //上锁 FLASH 控制寄存器访问
    return HAL_OK;
}
/**
 * @brief
 * @param address 要写入的数据流的起始地址
 * @param pData 写入数据的指针
 * @param word_count 要写入的字数
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Stm32flash_WritePage(uint32_t address, uint32_t *pData, uint32_t word_count)
{
    HAL_StatusTypeDef status = HAL_OK;  //函数返还状态

    if (pData == NULL || word_count == 0U || word_count > STM32FLASH_PAGE_WORDS) //传入值合法性判断
        return HAL_ERROR;
    if ((address % 4U) != 0U) //地址合法性判断
        return HAL_ERROR;

    Stm32flash_EraseAllPage(address);   //先擦除该页，再写入

    status  = HAL_FLASH_Unlock();//解锁 FLASH 控制寄存器访问
    for (uint32_t i = 0U; i < word_count; i++)
    {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + (4U * i), pData[i]);   //依次写入字
        //写入失败
        if (status != HAL_OK)
        {
            HAL_FLASH_Lock();//上锁 FLASH 控制寄存器访问
            printf("Write Page Failed.\r\n");
            return status;
        }
    }

    //写入成功
    HAL_FLASH_Lock(); //上锁 FLASH 控制寄存器访问
    return HAL_OK;
}

