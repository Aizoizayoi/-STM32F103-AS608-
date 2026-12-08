//
// Created by Administrator on 2026/12/7.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
#include <stdint.h>
#include "pcf8574_drv.h"

#define MATRIXKEY_BUF_MAX    127U
#define MATRIXKEY_PWD_LEN    6U

pcf8574_sta_t MatrixKey_ReadChar(char *ch);
pcf8574_sta_t MatrixKey_ReadPwd(uint8_t *pwd, uint8_t pwd_len);
uint8_t MatrixKey_MapDigit(uint8_t key);
#endif //STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
