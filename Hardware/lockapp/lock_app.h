//
// Created by Administrator on 2026/12/11.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_LOCK_APP_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_LOCK_APP_H
#include "stm32f1xx_hal.h"
HAL_StatusTypeDef matrix_pwd_verify(char *password,uint8_t len);
void lock_app(void);
#endif //STM32_FINGERPRINT_PASSWORD_LOCK_LOCK_APP_H
