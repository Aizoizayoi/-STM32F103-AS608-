//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_FINGERPRINT_APP_H
#define CUBEMX_TEMP_FINGERPRINT_APP_H

#include <stdint.h>
#include "fingerprint/as608_drv.h"

#define FINGER_NAME_MAX_LEN     10U     /* 含结尾 '\0' */
#define FINGER_MAP_NUM      10U     /* 本机姓名表容量，下标即页号 */

typedef struct
{
    uint16_t page_id;
    uint8_t  used;                          /* 0 空位，1 已录入。页号 0 是合法 ID */
    uint8_t  name[FINGER_NAME_MAX_LEN];
} finger_map_t;

/* 本机函数结果，不是 AS608 确认码 */
typedef enum
{
    FINGER_OK = 0,
    FINGER_TIMEOUT,
    FINGER_ERR,
    FINGER_RETRY,
    FINGER_BUSY,
    FINGER_OVERFLOW
} finger_result_t;

typedef enum
{
    FINGER_STEP_START = 0,
    FINGER_STEP_IMG,
    FINGER_STEP_CHAR,
    FINGER_STEP_MATCH,
    FINGER_STEP_MERGE,
    FINGER_STEP_STORE
} finger_step_t;

void Fingerprint_UI(void);
as608_ack_t Fingerprint_Enroll(uint16_t page_id);
void Fingerprint_Match(void);
as608_ack_t Fingerprint_Delete(uint16_t page_id, uint16_t count);
void Fingerprint_Clear(void);

void Fingerprint_OpenDoor(void);
#endif //CUBEMX_TEMP_FINGERPRINT_APP_H
