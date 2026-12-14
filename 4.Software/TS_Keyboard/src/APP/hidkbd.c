/********************************** (C) COPYRIGHT *******************************
 * File Name          : hidkbd.c
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2018/12/10
 Description        : HID键盘应用程序，初始化广播参数，然后广播直到连接建立，定时上传键值
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/*********************************************************************
 * 头文件包含
 */
#include "CONFIG.h"
#include "devinfoservice.h"
#include "battservice.h"
#include "hidkbdservice.h"
#include "hiddev.h"
#include "hidkbd.h"
#include "keymap.h"
#include "transport.h"

/*********************************************************************
 * 宏定义
 */
// HID键盘输入报告长度
#define HID_KEYBOARD_IN_RPT_LEN              8

// HID LED输出报告长度
#define HID_LED_OUT_RPT_LEN                  1

// HID消费键输入报告长度
#define HID_CONSUMER_IN_RPT_LEN              2

/*********************************************************************
 * 常量
 */
// 参数更新延迟
#define START_PARAM_UPDATE_EVT_DELAY         12800

// PHY更新延迟
#define START_PHY_UPDATE_DELAY               1600

// HID空闲超时（毫秒）；设为零则禁用超时
#define DEFAULT_HID_IDLE_TIMEOUT             60000

// 最小连接间隔（单位1.25ms）
#define DEFAULT_DESIRED_MIN_CONN_INTERVAL    8

// 最大连接间隔（单位1.25ms）
#define DEFAULT_DESIRED_MAX_CONN_INTERVAL    8

// 从机延迟
#define DEFAULT_DESIRED_SLAVE_LATENCY        0

// 监督超时值（单位10ms）
#define DEFAULT_DESIRED_CONN_TIMEOUT         500

// 默认密码
#define DEFAULT_PASSCODE                     0

// 默认GAP配对模式
#define DEFAULT_PAIRING_MODE                 GAPBOND_PAIRING_MODE_WAIT_FOR_REQ

// 默认MITM模式（TRUE表示配对时需要密码或OOB）
#define DEFAULT_MITM_MODE                    FALSE

// 默认绑定模式，TRUE表示绑定
#define DEFAULT_BONDING_MODE                 TRUE

// 默认GAP绑定I/O能力
#define DEFAULT_IO_CAPABILITIES              GAPBOND_IO_CAP_NO_INPUT_NO_OUTPUT

// 电池电量低于此百分比时为临界状态
#define DEFAULT_BATT_CRITICAL_LEVEL          6

/*********************************************************************
 * 类型定义
 */

/*********************************************************************
 * 全局变量
 */

// 任务ID
static uint8_t hidEmuTaskId = INVALID_TASK_ID;

/*********************************************************************
 * 外部变量
 */

/*********************************************************************
 * 外部函数
 */

/*********************************************************************
 * 局部变量
 */

// GAP配置文件 - 扫描响应数据中的名称属性
static uint8_t scanRspData[] = {
    0x05, // 本数据长度
    GAP_ADTYPE_SLAVE_CONN_INTERVAL_RANGE,
    LO_UINT16(DEFAULT_DESIRED_MIN_CONN_INTERVAL), // 100ms
    HI_UINT16(DEFAULT_DESIRED_MIN_CONN_INTERVAL),
    LO_UINT16(DEFAULT_DESIRED_MAX_CONN_INTERVAL), // 1s
    HI_UINT16(DEFAULT_DESIRED_MAX_CONN_INTERVAL),

    // 服务UUID
    0x05, // 本数据长度
    GAP_ADTYPE_16BIT_MORE,
    LO_UINT16(HID_SERV_UUID),
    HI_UINT16(HID_SERV_UUID),
    LO_UINT16(BATT_SERV_UUID),
    HI_UINT16(BATT_SERV_UUID),

    // 发射功率等级
    0x02, // 本数据长度
    GAP_ADTYPE_POWER_LEVEL,
    0 // 0dBm
};

// 广播数据
static uint8_t advertData[] = {
    // 标志
    0x02, // 本数据长度
    GAP_ADTYPE_FLAGS,
    GAP_ADTYPE_FLAGS_LIMITED | GAP_ADTYPE_FLAGS_BREDR_NOT_SUPPORTED,

    // 外观
    0x03, // 本数据长度
    GAP_ADTYPE_APPEARANCE,
    LO_UINT16(GAP_APPEARE_HID_KEYBOARD),
    HI_UINT16(GAP_APPEARE_HID_KEYBOARD),

    0x0D,                           // 本数据长度
    GAP_ADTYPE_LOCAL_NAME_COMPLETE, // AD类型 = 完整本地名称
    'H',
    'I',
    'D',
    ' ',
    'K',
    'e',
    'y',
    'b',
    'r',
    'o',
    'a',
    'd',  // 连接间隔范围
};

// 设备名称属性值
static const uint8_t attDeviceName[GAP_DEVICE_NAME_LEN] = "TS Keyboard";

// HID设备配置
static hidDevCfg_t hidEmuCfg = {
    DEFAULT_HID_IDLE_TIMEOUT, // 空闲超时
    HID_FEATURE_FLAGS         // HID特性标志
};

static uint16_t hidEmuConnHandle = GAP_CONNHANDLE_INIT;

// BLE 是否被传输层挂起（切到 USB 时为 1，阻止状态机自动恢复广播）
static uint8_t s_ble_suspended = 0;

/*********************************************************************
 * 局部函数
 */

static void    hidEmu_ProcessTMOSMsg(tmos_event_hdr_t *pMsg);
static uint8_t hidEmuRcvReport(uint8_t len, uint8_t *pData);
static uint8_t hidEmuRptCB(uint8_t id, uint8_t type, uint16_t uuid,
                           uint8_t oper, uint16_t *pLen, uint8_t *pData);
static void    hidEmuEvtCB(uint8_t evt);
static void    hidEmuStateCB(gapRole_States_t newState, gapRoleEvent_t *pEvent);
// BLE 通道启停回调，切模式时由传输层调用
static void    hidEmuBleCtrl(uint8_t enable);

/*********************************************************************
 * 配置文件回调
 */

static hidDevCB_t hidEmuHidCBs = {
    hidEmuRptCB,
    hidEmuEvtCB,
    NULL,
    hidEmuStateCB};

/*********************************************************************
 * 公共函数
 */

/*********************************************************************
 * @fn      HidEmu_Init
 *
 * @brief   HID模拟键盘应用任务初始化函数。
 *          在初始化期间调用，应包含任何应用特定的初始化
 *          （如硬件初始化/设置、表初始化、上电通知等）。
 *
 * @param   task_id - 由TMOS分配的ID，用于发送消息和设置定时器。
 *
 * @return  无
 */
void HidEmu_Init()
{
    hidEmuTaskId = TMOS_ProcessEventRegister(HidEmu_ProcessEvent);

    // 设置GAP外设角色配置文件
    {
        uint8_t initial_advertising_enable = TRUE;

        // 设置GAP角色参数
        GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);

        GAPRole_SetParameter(GAPROLE_ADVERT_DATA, sizeof(advertData), advertData);
        GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scanRspData), scanRspData);
    }

    // 设置GAP特性
    GGS_SetParameter(GGS_DEVICE_NAME_ATT, sizeof(attDeviceName), (void *)attDeviceName);

    // 设置GAP绑定管理器
    {
        uint32_t passkey = DEFAULT_PASSCODE;
        uint8_t  pairMode = DEFAULT_PAIRING_MODE;
        uint8_t  mitm = DEFAULT_MITM_MODE;
        uint8_t  ioCap = DEFAULT_IO_CAPABILITIES;
        uint8_t  bonding = DEFAULT_BONDING_MODE;
        GAPBondMgr_SetParameter(GAPBOND_PERI_DEFAULT_PASSCODE, sizeof(uint32_t), &passkey);
        GAPBondMgr_SetParameter(GAPBOND_PERI_PAIRING_MODE, sizeof(uint8_t), &pairMode);
        GAPBondMgr_SetParameter(GAPBOND_PERI_MITM_PROTECTION, sizeof(uint8_t), &mitm);
        GAPBondMgr_SetParameter(GAPBOND_PERI_IO_CAPABILITIES, sizeof(uint8_t), &ioCap);
        GAPBondMgr_SetParameter(GAPBOND_PERI_BONDING_ENABLED, sizeof(uint8_t), &bonding);
    }

    // 设置电池特性值
    {
        uint8_t critical = DEFAULT_BATT_CRITICAL_LEVEL;
        Batt_SetParameter(BATT_PARAM_CRITICAL_LEVEL, sizeof(uint8_t), &critical);
    }

    // 设置HID键盘服务
    Hid_AddService();

    // 注册HID设备回调
    HidDev_Register(&hidEmuCfg, &hidEmuHidCBs);

    KeyMatrix_Init();

    // 初始化双模传输层，默认 BLE 通道；注册 BLE 启停回调供切模式使用
    Transport_Init();
    Transport_RegisterBleCtrl(hidEmuBleCtrl);

    tmos_set_event(hidEmuTaskId, START_DEVICE_EVT);
    tmos_start_task(hidEmuTaskId, KEY_SCAN_EVT, MS1_TO_SYSTEM_TIME(MATRIX_SCAN_INTERVAL_MS));
}

/*********************************************************************
 * @fn      HidEmu_ProcessEvent
 *
 * @brief   HID模拟键盘应用任务事件处理函数。
 *          调用此函数处理任务的所有事件，包括定时器、
 *          消息和任何用户定义的事件。
 *
 * @param   task_id  - TMOS分配的任务ID。
 * @param   events   - 待处理事件，为位图，可包含多个事件。
 *
 * @return  未处理的事件
 */
uint16_t HidEmu_ProcessEvent(uint8_t task_id, uint16_t events)
{
    if(events & SYS_EVENT_MSG)
    {
        uint8_t *pMsg;

        if((pMsg = tmos_msg_receive(hidEmuTaskId)) != NULL)
        {
            hidEmu_ProcessTMOSMsg((tmos_event_hdr_t *)pMsg);

            tmos_msg_deallocate(pMsg);
        }

        return (events ^ SYS_EVENT_MSG);
    }

    if(events & START_DEVICE_EVT)
    {
        return (events ^ START_DEVICE_EVT);
    }

    if(events & START_PARAM_UPDATE_EVT)
    {
        GAPRole_PeripheralConnParamUpdateReq(hidEmuConnHandle,
                                             DEFAULT_DESIRED_MIN_CONN_INTERVAL,
                                             DEFAULT_DESIRED_MAX_CONN_INTERVAL,
                                             DEFAULT_DESIRED_SLAVE_LATENCY,
                                             DEFAULT_DESIRED_CONN_TIMEOUT,
                                             hidEmuTaskId);

        return (events ^ START_PARAM_UPDATE_EVT);
    }

    if(events & START_PHY_UPDATE_EVT)
    {
        PRINT("Send Phy Update %x...\n", GAPRole_UpdatePHY(hidEmuConnHandle, 0, 
                    GAP_PHY_BIT_LE_2M, GAP_PHY_BIT_LE_2M, GAP_PHY_OPTIONS_NOPRE));

        return (events ^ START_PHY_UPDATE_EVT);
    }

    if(events & KEY_SCAN_EVT)
    {
        KeyMatrix_Scan();

        if(KeyMatrix_HasChange())
        {
            KeyMatrix_ResetChange();

            keyboard_report_t report;
            KeyMatrix_GetReport(&report);

            // 经传输层按当前模式（BLE/USB）分发上报
            uint8_t ret;
            ret = Transport_SendKeyboard(&report);
            PRINT("kbd ret=%d\n", ret);
            if(report.consumer_code > 0)
            {
                ret = Transport_SendConsumer(report.consumer_code);
                PRINT("con ret=%d\n", ret);
            }
        }

        tmos_start_task(hidEmuTaskId, KEY_SCAN_EVT, MS1_TO_SYSTEM_TIME(MATRIX_SCAN_INTERVAL_MS));
        return (events ^ KEY_SCAN_EVT);
    }
    return 0;
}

/*********************************************************************
 * @fn      hidEmu_ProcessTMOSMsg
 *
 * @brief   处理传入的任务消息。
 *
 * @param   pMsg - 待处理消息
 *
 * @return  无
 */
static void hidEmu_ProcessTMOSMsg(tmos_event_hdr_t *pMsg)
{
    switch(pMsg->event)
    {
        default:
            break;
    }
}

/*********************************************************************
 * @fn      hidEmuBleCtrl
 *
 * @brief   BLE 通道启停回调，切模式时由传输层调用。
 *          enable = TRUE  恢复 BLE：重新使能广播
 *          enable = FALSE 暂停 BLE：断开已有连接并停止广播
 *                         （切到 USB 时调用，避免一个按键同时打到两台主机）
 *
 * @param   enable - 是否恢复 BLE
 *
 * @return  无
 */
static void hidEmuBleCtrl(uint8_t enable)
{
    PRINT("[BleCtrl] %s\n", enable ? "RESUME(adv on)" : "SUSPEND(disconnect+adv off)");
    s_ble_suspended = (enable) ? 0 : 1;

    if(enable)
    {
        // 恢复广播
        uint8_t initial_advertising_enable = TRUE;
        GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);
        PRINT("[BleCtrl] resume: adv enabled\n");
    }
    else
    {
        // 断开已有 BLE 连接
        if(hidEmuConnHandle != GAP_CONNHANDLE_INIT)
        {
            PRINT("[BleCtrl] suspend: terminate conn=%04x\n", hidEmuConnHandle);
            GAPRole_TerminateLink(hidEmuConnHandle);
            hidEmuConnHandle = GAP_CONNHANDLE_INIT;
        }
        else
        {
            PRINT("[BleCtrl] suspend: no active conn\n");
        }
        // 停止广播
        uint8_t initial_advertising_enable = FALSE;
        GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);
        PRINT("[BleCtrl] suspend: adv disabled\n");
    }
}

/*********************************************************************
 * @fn      hidEmuStateCB
 *
 * @brief   GAP状态变化回调函数。
 *
 * @param   newState - 新状态
 *
 * @return  无
 */
static void hidEmuStateCB(gapRole_States_t newState, gapRoleEvent_t *pEvent)
{
    switch(newState & GAPROLE_STATE_ADV_MASK)
    {
        case GAPROLE_STARTED:
        {
            uint8_t ownAddr[6];
            GAPRole_GetParameter(GAPROLE_BD_ADDR, ownAddr);
            GAP_ConfigDeviceAddr(ADDRTYPE_STATIC, ownAddr);
            PRINT("Initialized..\n");
        }
        break;

        case GAPROLE_ADVERTISING:
            if(pEvent->gap.opcode == GAP_MAKE_DISCOVERABLE_DONE_EVENT)
            {
                PRINT("Advertising..\n");
            }
            break;

        case GAPROLE_CONNECTED:
            if(pEvent->gap.opcode == GAP_LINK_ESTABLISHED_EVENT)
            {
                gapEstLinkReqEvent_t *event = (gapEstLinkReqEvent_t *)pEvent;

                // 获取连接句柄
                hidEmuConnHandle = event->connectionHandle;
                tmos_start_task(hidEmuTaskId, START_PARAM_UPDATE_EVT, START_PARAM_UPDATE_EVT_DELAY);
                PRINT("Connected..\n");
            }
            break;

        case GAPROLE_CONNECTED_ADV:
            if(pEvent->gap.opcode == GAP_MAKE_DISCOVERABLE_DONE_EVENT)
            {
                PRINT("Connected Advertising..\n");
            }
            break;

        case GAPROLE_WAITING:
            if(pEvent->gap.opcode == GAP_END_DISCOVERABLE_DONE_EVENT)
            {
                PRINT("Waiting for advertising..\n");
            }
            else if(pEvent->gap.opcode == GAP_LINK_TERMINATED_EVENT)
            {
                PRINT("Disconnected.. Reason:%x\n", pEvent->linkTerminate.reason);
                hidEmuConnHandle = GAP_CONNHANDLE_INIT;
            }
            else if(pEvent->gap.opcode == GAP_LINK_ESTABLISHED_EVENT)
            {
                PRINT("Advertising timeout..\n");
            }
            // 使能广播（传输层挂起 BLE 期间不自动恢复，避免与 USB 通道同时工作）
            if(!s_ble_suspended)
            {
                uint8_t initial_advertising_enable = TRUE;
                // 设置GAP角色参数
                GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);
            }
            break;

        case GAPROLE_ERROR:
            PRINT("Error %x ..\n", pEvent->gap.opcode);
            break;

        default:
            break;
    }
}

/*********************************************************************
 * @fn      hidEmuRcvReport
 *
 * @brief   处理接收到的HID键盘报告。
 *
 * @param   len   - 报告长度。
 * @param   pData - 报告数据。
 *
 * @return  状态
 */
static uint8_t hidEmuRcvReport(uint8_t len, uint8_t *pData)
{
    // 验证数据长度
    if(len == HID_LED_OUT_RPT_LEN)
    {
        // 设置LED
        return SUCCESS;
    }
    else
    {
        return ATT_ERR_INVALID_VALUE_SIZE;
    }
}

/*********************************************************************
 * @fn      hidEmuRptCB
 *
 * @brief   HID设备报告回调函数。
 *
 * @param   id    - HID报告ID。
 * @param   type  - HID报告类型。
 * @param   uuid  - 属性UUID。
 * @param   oper  - 操作：读、写等。
 * @param   pLen  - 报告长度。
 * @param   pData - 报告数据。
 *
 * @return  GATT状态码。
 */
static uint8_t hidEmuRptCB(uint8_t id, uint8_t type, uint16_t uuid,
                           uint8_t oper, uint16_t *pLen, uint8_t *pData)
{
    uint8_t status = SUCCESS;

    // 写操作
    if(oper == HID_DEV_OPER_WRITE)
    {
        if(uuid == REPORT_UUID)
        {
            // 处理LED输出报告的写入；忽略其他报告
            if(type == HID_REPORT_TYPE_OUTPUT)
            {
                status = hidEmuRcvReport(*pLen, pData);
            }
        }

        if(status == SUCCESS)
        {
            status = Hid_SetParameter(id, type, uuid, *pLen, pData);
        }
    }
    // 读操作
    else if(oper == HID_DEV_OPER_READ)
    {
        status = Hid_GetParameter(id, type, uuid, pLen, pData);
    }
    // 通知已使能
    else if(oper == HID_DEV_OPER_ENABLE)
    {
    }
    return status;
}

/*********************************************************************
 * @fn      hidEmuEvtCB
 *
 * @brief   HID设备事件回调函数。
 *
 * @param   evt - 事件ID。
 *
 * @return  无
 */
static void hidEmuEvtCB(uint8_t evt)
{
    // 处理进入/退出挂起或进入/退出启动模式
    return;
}

/*********************************************************************
*********************************************************************/
