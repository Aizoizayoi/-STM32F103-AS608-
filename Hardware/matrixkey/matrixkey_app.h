//
// Created by Administrator on 2026/12/7.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
#include <stdint.h>
#include "stm32f1xx_hal.h"
#include "pcf8574_drv.h"



typedef enum
{
    MATRIX_EVT_IDLE=0U,
    MATRIX_EVT_ENTER=1U,
    MATRIX_EVT_BACKSPACE=2U,
    MATRIX_EVT_DIGIT=3U,
    MATRIX_EVT_CHANGE_PWD=4U,
}s_matrix_evt;

#define PWD_CHANGE_RETRY  3U
#define MATRIXKEY_BUF_MAX    127U
#define MATRIXKEY_PWD_LEN    6U

void Matrix_Input_Reset(void);
HAL_StatusTypeDef Matrix_PWD_Verify(char *pwd, const uint16_t len);
HAL_StatusTypeDef Matrix_PWD_Change(void);
s_matrix_evt Matrix_GetEvt(char *password);
HAL_StatusTypeDef matrix_pwd_verify(char *password,uint8_t len);
void Matrix_PWD_Change_Start(void);
uint8_t Matrix_PWD_Change_IsBusy(void);

HAL_StatusTypeDef Matrix_Save_PWD();
HAL_StatusTypeDef Matrix_Get_PWD();
#endif //STM32_FINGERPRINT_PASSWORD_LOCK_MATRIXKEY_APP_H
