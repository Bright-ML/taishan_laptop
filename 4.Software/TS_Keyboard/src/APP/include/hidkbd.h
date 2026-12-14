/********************************** (C) COPYRIGHT *******************************
 * File Name          : hidkbd.h
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2018/12/10
 Description        : HID键盘应用头文件
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

#ifndef HIDKBD_H
#define HIDKBD_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * 头文件包含
 */

/*********************************************************************
 * 常量
 */

// 任务事件
#define START_DEVICE_EVT          0x0001
#define KEY_SCAN_EVT              0x0002
#define START_PARAM_UPDATE_EVT    0x0004
#define START_PHY_UPDATE_EVT      0x0008
/*********************************************************************
 * 宏定义
 */

/*********************************************************************
 * 函数
 */

/*********************************************************************
 * 全局变量
 */

/*
 * BLE应用任务初始化
 */
extern void HidEmu_Init(void);

/*
 * BLE应用任务事件处理
 */
extern uint16_t HidEmu_ProcessEvent(uint8_t task_id, uint16_t events);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
