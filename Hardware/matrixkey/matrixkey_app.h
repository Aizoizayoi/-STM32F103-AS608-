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
#define MATRIXKEY_BUF_MAX    128U   /* 与 CH340_RX_SIZE 对齐，可容纳一帧含 '\0' */
#define MATRIXKEY_PWD_LEN    6U
#define MATRIXKEY_DEFAULT_PWD "123456"  /* 默认密码，Flash 密码页空白或损坏时回退使用 */
/* 密码字节数(含 '\0') 向上取整到 word 个数，供 Flash 按字读写 */
#define MATRIXKEY_PWD_BYTES  (MATRIXKEY_PWD_LEN + 1U)
#define MATRIXKEY_PWD_WORDS  ((MATRIXKEY_PWD_BYTES + 3U) / 4U)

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
