/********************************** (C) COPYRIGHT *******************************
 * File Name          : transport.h
 * Author             : TS
 * Version            : V1.0
 * Date               : 2026/08/02
 * Description        : 双模传输层抽象，统一 BLE 与 USB 两条上报通道
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

#ifndef TRANSPORT_H
#define TRANSPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "CONFIG.h"
#include "keymap.h"

/*********************************************************************
 * 常量与类型
 */

// 当前激活的传输通道
typedef enum
{
    TRANSPORT_BLE = 0, // 蓝牙通道
    TRANSPORT_USB = 1  // 有线 USB 通道
} transport_t;

/*********************************************************************
 * 回调
 */

// BLE 通道启停回调，由 hidkbd 模块注册。
// enable = TRUE  恢复 BLE（重新广播，允许连接）
// enable = FALSE 暂停 BLE（断开连接并停止广播，避免与 USB 重复输入）
typedef void (*transport_ble_ctrl_cb_t)(uint8_t enable);

/*********************************************************************
 * API
 */

/**
 * @brief   传输层初始化，默认激活 BLE 通道
 */
void Transport_Init(void);

/**
 * @brief   获取当前激活的传输通道
 */
transport_t Transport_GetActive(void);

/**
 * @brief   切换激活的传输通道，并触发 BLE 通道的启停
 *
 * @param   t - 目标通道
 */
void Transport_SetActive(transport_t t);

/**
 * @brief   注册 BLE 通道启停回调（由 hidkbd 模块注册）
 */
void Transport_RegisterBleCtrl(transport_ble_ctrl_cb_t cb);

/**
 * @brief   发送键盘报告，按当前激活通道分发
 *
 * @param   rpt - 键盘报告指针
 *
 * @return  0 表示成功
 */
uint8_t Transport_SendKeyboard(const keyboard_report_t *rpt);

/**
 * @brief   发送 Consumer 报告，按当前激活通道分发
 *
 * @param   consumer_code - Consumer 使用码
 *
 * @return  0 表示成功
 */
uint8_t Transport_SendConsumer(uint16_t consumer_code);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* TRANSPORT_H */
