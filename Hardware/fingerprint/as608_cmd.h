//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_AS608_CMD_H
#define CUBEMX_TEMP_AS608_CMD_H
/* 指令码与手册一致，含手册里的原有拼写 */
#define PS_GetImage          0x01U
#define PS_GenChar           0x02U
#define PS_Match             0x03U
#define PS_Search            0x04U
#define PS_RegModel          0x05U
#define PS_StoreChar         0x06U
#define PS_LoadChar          0x07U
#define PS_UpChar            0x08U
#define PS_DownChar          0x09U
#define PS_UpImage           0x0AU
#define PS_DownImage         0x0BU
#define PS_DeletChar         0x0CU
#define PS_Empty             0x0DU
#define PS_WriteReg          0x0EU
#define PS_ReadSysPara       0x0FU
#define PS_Enroll            0x10U
#define PS_Identify          0x11U
#define PS_SetPwd            0x12U
#define PS_VfyPwd            0x13U
#define PS_GetRandomCode     0x14U
#define PS_SetChipAddr       0x15U
#define PS_ReadINFpage       0x16U
#define PS_Port_Control      0x17U
#define PS_WriteNotepad      0x18U
#define PS_ReadNotepad       0x19U
#define PS_BurnCode          0x1AU
#define PS_HighSpeedSearch   0x1BU
#define PS_GenBinImage       0x1CU
#define PS_ValidTempletenum  0x1DU
#define PS_UserGPIOCommand   0x1EU
#define PS_ReadIndexTable    0x1FU


#endif //CUBEMX_TEMP_AS608_CMD_H
