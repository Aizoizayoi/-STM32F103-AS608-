//
// Created by Administrator on 2026/12/7.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_PCF8574_DRV_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_PCF8574_DRV_H
#include <stdint.h>

/* 7 位地址 0x20，HAL 发送时左移 1 位 */
#define PCF8574_ADDR    (0x20U << 1)

typedef enum
{
	PCF8574_OK = 0x00U,
	PCF8574_ERR,
	PCF8574_BUSY,
	PCF8574_TIMEOUT
} pcf8574_sta_t;

pcf8574_sta_t PCF8574_Get_KeyNumber(uint8_t *key);
pcf8574_sta_t PCF8574_Get_KeyAck(uint8_t *key_byte);
uint8_t Get_pcf8574_int_flag(void);
void Set_pcf8574_int_flag(uint8_t arm);
#endif
