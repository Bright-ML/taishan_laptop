/********************************** (C) COPYRIGHT *******************************
 * File Name          : transport.c
 * Author             : TS
 * Version            : V1.0
 * Date               : 2026/08/02
 * Description        : 双模传输层实现，统一分发 BLE / USB 两条上报通道
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
/* 头文件包含 */
#include "CONFIG.h"
#include "transport.h"
#include "hiddev.h"
#include "hidkbdservice.h"
#include "usbkbd.h"

/*********************************************************************
 * 局部变量
 */

// 当前激活的传输通道，上电默认 BLE
static transport_t s_active = TRANSPORT_BLE;

// BLE 通道启停回调，由 hidkbd 注册
static transport_ble_ctrl_cb_t s_ble_ctrl = NULL;

/*********************************************************************
 * 局部函数
 */

/*********************************************************************
 * @fn      ble_send_keyboard
 *
 * @brief   通过 BLE 通道发送键盘报告
 *
 * @param   rpt - 键盘报告指针
 *
 * @return  HidDev_Report 返回值
 */
static uint8_t ble_send_keyboard(const keyboard_report_t *rpt)
{
    uint8_t buf[8];
    uint8_t i;

    buf[0] = rpt->modifier;
    buf[1] = 0;
    for(i = 0; i < 6; i++)
    {
        buf[2 + i] = (rpt->key_count > i) ? rpt->keys[i] : 0;
    }

    return HidDev_Report(HID_RPT_ID_KEY_IN, HID_REPORT_TYPE_INPUT, 8, buf);
}

/*********************************************************************
 * @fn      ble_send_consumer
 *
 * @brief   通过 BLE 通道发送 Consumer 报告
 *
 * @param   consumer_code - Consumer 使用码
 *
 * @return  HidDev_Report 返回值
 */
static uint8_t ble_send_consumer(uint16_t consumer_code)
{
    uint8_t buf[2];

    buf[0] = LO_UINT16(consumer_code);
    buf[1] = HI_UINT16(consumer_code);

    return HidDev_Report(HID_RPT_ID_CONSUMER_IN, HID_REPORT_TYPE_INPUT, 2, buf);
}

/*********************************************************************
 * 公共函数
 */

/*********************************************************************
 * @fn      Transport_Init
 */
void Transport_Init(void)
{
    s_active = TRANSPORT_BLE;
    s_ble_ctrl = NULL;
    PRINT("[Transport] init, active=BLE\n");
}

/*********************************************************************
 * @fn      Transport_GetActive
 */
transport_t Transport_GetActive(void)
{
    return s_active;
}

/*********************************************************************
 * @fn      Transport_RegisterBleCtrl
 */
void Transport_RegisterBleCtrl(transport_ble_ctrl_cb_t cb)
{
    s_ble_ctrl = cb;
}

/*********************************************************************
 * @fn      Transport_SetActive
 *
 * @brief   切换激活通道。切到 USB 时暂停 BLE，切到 BLE 时恢复 BLE。
 */
void Transport_SetActive(transport_t t)
{
    if(t == s_active)
    {
        return;
    }

    PRINT("[Transport] switch %d->%d (ble_ctrl=%s)\n",
          s_active, t, s_ble_ctrl ? "reg" : "NULL");
    s_active = t;

    if(t == TRANSPORT_USB)
    {
        // 切到 USB：暂停 BLE，避免一个按键同时打到两台主机
        if(s_ble_ctrl)
        {
            s_ble_ctrl(FALSE);
        }
        PRINT("[Transport] now active=USB\n");
    }
    else
    {
        // 切回 BLE：恢复广播
        if(s_ble_ctrl)
        {
            s_ble_ctrl(TRUE);
        }
        PRINT("[Transport] now active=BLE\n");
    }
}

/*********************************************************************
 * @fn      Transport_SendKeyboard
 */
uint8_t Transport_SendKeyboard(const keyboard_report_t *rpt)
{
    if(s_active == TRANSPORT_USB)
    {
        return USBKbd_SendKeyboard(rpt);
    }
    return ble_send_keyboard(rpt);
}

/*********************************************************************
 * @fn      Transport_SendConsumer
 */
uint8_t Transport_SendConsumer(uint16_t consumer_code)
{
    if(s_active == TRANSPORT_USB)
    {
        return USBKbd_SendConsumer(consumer_code);
    }
    return ble_send_consumer(consumer_code);
}

/*********************************************************************
*********************************************************************/
