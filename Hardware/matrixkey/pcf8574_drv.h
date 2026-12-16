//
// Created by Administrator on 2026/12/7.
//

#ifndef STM32_FINGERPRINT_PASSWORD_LOCK_PCF8574_DRV_H
#define STM32_FINGERPRINT_PASSWORD_LOCK_PCF8574_DRV_H

#include <stdint.h>

typedef enum
{
    KEY34_NONE = 0,
    KEY34_0,
    KEY34_1,
    KEY34_2,
    KEY34_3,
    KEY34_4,
    KEY34_5,
    KEY34_6,
    KEY34_7,
    KEY34_8,
    KEY34_9,
    KEY34_BACKSPACE, /* 回退键 */
    KEY34_ENTER      /* Enter 键 */

} s_Key3x4_t;

uint8_t PCF8574_Keypad_Receive(void);
s_Key3x4_t PCF8574_Keypad3x4_Receive(void);

#endif
