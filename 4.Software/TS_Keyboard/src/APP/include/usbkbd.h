/********************************** (C) COPYRIGHT *******************************
 * File Name          : usbkbd.h
 * Author             : TS
 * Version            : V1.0
 * Date               : 2026/08/02
 * Description        : USB HID 键盘应用层接口（双模中的有线通道）
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

#ifndef USBKBD_H
#define USBKBD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "CONFIG.h"
#include "keymap.h"

/*********************************************************************
 * API
 */

/**
 * @brief   USB HID 键盘初始化：配置端点缓冲、使能 USB 中断、开始等待主机枚举
 */
void USBKbd_Init(void);

/**
 * @brief   通过 USB 上报键盘报告
 *          - Report 协议：发送 [ReportID=1][modifier][0][6 keys] 共 9 字节
 *          - Boot   协议：发送 [modifier][0][6 keys] 共 8 字节
 *          若 EP1 IN 端点忙（上一包尚未被主机取走），则缓存该报告稍后重发
 *
 * @param   rpt - 键盘报告指针
 *
 * @return  0 成功，非 0 表示当前未就绪/忙
 */
uint8_t USBKbd_SendKeyboard(const keyboard_report_t *rpt);

/**
 * @brief   通过 USB 上报 Consumer 报告（Report 协议下生效，Boot 协议下忽略）
 *
 * @param   consumer_code - Consumer 使用码
 *
 * @return  0 成功，非 0 表示当前未就绪/忙
 */
uint8_t USBKbd_SendConsumer(uint16_t consumer_code);

/**
 * @brief   USB 是否已被主机枚举配置完成
 */
uint8_t USBKbd_IsConfigured(void);

/**
 * @brief   USB 是否处于挂起/拔出状态
 */
uint8_t USBKbd_IsSuspended(void);

/**
 * @brief   主循环轮询任务：检测 USB 枚举/挂起状态变化以切换传输通道，
 *          并在 EP1 空闲时补发缓存的键盘报告
 */
void USBKbd_Task(void);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* USBKBD_H */
