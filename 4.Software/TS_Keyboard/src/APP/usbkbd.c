/********************************** (C) COPYRIGHT *******************************
 * File Name          : usbkbd.c
 * Author             : TS
 * Version            : V1.0
 * Date               : 2026/08/02
 * Description        : USB HID 键盘应用层实现（双模中的有线通道）
 *                      本板 USB 接在 CH583 的 USB1 控制器引脚：
 *                        PB11 = UD+（D+），PB10 = UD-（D-）
 *                      （CH583M 引脚图：Pin14=PB11/UD+，Pin15=PB10/UD-）
 *                      在此实现：
 *                        - USB 描述符（Device/Config/String/HID Report）
 *                        - USB_DevTransProcess（EP0 SETUP 及端点事务处理）
 *                        - DevEP1_OUT_Deal（主机 LED 输出报告）
 *                        - USB_IRQHandler（USB 中断服务）
 *                        - 对外上报 API
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
/* 头文件包含 */
#include "CONFIG.h"
#include "usbkbd.h"
#include "transport.h"
#include "hidkbdservice.h"

/*********************************************************************
 * USB 请求类型与描述符类型宏（底层头文件未提供，此处自定义）
 */
#define USB_REQ_TYP_MASK        0x60
#define USB_REQ_TYP_STANDARD    0x00
#define USB_REQ_TYP_CLASS       0x20
#define USB_REQ_TYP_VENDOR      0x40
#define USB_REQ_DIR_D2H         0x80 // 设备到主机

#define USB_GET_STATUS          0x00
#define USB_CLEAR_FEATURE       0x01
#define USB_SET_FEATURE         0x03
#define USB_SET_ADDRESS         0x05
#define USB_GET_DESCRIPTOR      0x06
#define USB_SET_DESCRIPTOR      0x07
#define USB_GET_CONFIGURATION   0x08
#define USB_SET_CONFIGURATION   0x09
#define USB_GET_INTERFACE       0x0A
#define USB_SET_INTERFACE       0x0B

#define USB_DESCR_TYP_DEVICE    0x01
#define USB_DESCR_TYP_CONFIG    0x02
#define USB_DESCR_TYP_STRING    0x03
#define USB_DESCR_TYP_HID       0x21
#define USB_DESCR_TYP_REPORT    0x22

// HID 类请求
#define HID_GET_REPORT          0x01
#define HID_GET_IDLE            0x02
#define HID_GET_PROTOCOL        0x03
#define HID_SET_REPORT          0x09
#define HID_SET_IDLE            0x0A
#define HID_SET_PROTOCOL        0x0B

// HID 协议模式
#define USB_HID_PROTOCOL_BOOT   0x00
#define USB_HID_PROTOCOL_REPORT 0x01

// 键盘 IN 报告长度
#define USB_KBD_BOOT_RPT_LEN    8  // Boot 协议：8 字节
#define USB_KBD_REPORT_RPT_LEN  9  // Report 协议：1 字节 ReportID + 8 字节
#define USB_CONSUMER_RPT_LEN    3  // Report 协议：1 字节 ReportID + 2 字节

// HID 描述符在配置描述符中的偏移
#define HID_DESC_OFFSET_IN_CFG  18

/*********************************************************************
 * 端点缓冲区（4 字节对齐，DMA 访问）
 * EP0_RAM：EP0(64) + EP4_OUT(64) + EP4_IN(64)
 * EP1_RAM：EP1_OUT(64) + EP1_IN(64)
 */
__attribute__((aligned(4))) static uint8_t EP0_RAM[64 + 64 + 64];
__attribute__((aligned(4))) static uint8_t EP1_RAM[64 + 64];

/*********************************************************************
 * USB 描述符
 */

// 设备描述符（VID=0x1A86 WCH，PID=0xFE1A 通用 HID，可按需修改）
static const uint8_t DevDesc[] = {
    0x12,       // bLength
    0x01,       // bDescriptorType (Device)
    0x10, 0x01, // bcdUSB 1.10
    0x00,       // bDeviceClass（由接口类指定）
    0x00,       // bDeviceSubClass
    0x00,       // bDeviceProtocol
    0x40,       // bMaxPacketSize0 = 64
    0x86, 0x1A, // idVendor = 0x1A86
    0x1A, 0xFE, // idProduct = 0xFE1A
    0x01, 0x00, // bcdDevice 1.00
    0x01,       // iManufacturer（字符串索引 1）
    0x02,       // iProduct（字符串索引 2）
    0x03,       // iSerialNumber（字符串索引 3）
    0x01        // bNumConfigurations
};

// HID 报告描述符（与 BLE hidReportMap 完全对齐：ReportID 1 键盘 + ReportID 2 Consumer）
// 注意：须在 CfgDesc 之前定义，以便 CfgDesc 中用 sizeof 取其长度
static const uint8_t HIDReportDesc[] = {
    0x05, 0x01,       // Usage Page (Generic Desktop)
    0x09, 0x06,       // Usage (Keyboard)
    0xA1, 0x01,       // Collection (Application)
    0x85, 0x01,       //   Report ID (1)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0xE0,       //   Usage Min (224)
    0x29, 0xE7,       //   Usage Max (231)
    0x15, 0x00,       //   Logical Min (0)
    0x25, 0x01,       //   Logical Max (1)
    0x75, 0x01,       //   Report Size (1)
    0x95, 0x08,       //   Report Count (8)
    0x81, 0x02,       //   Input (Data, Variable, Absolute)
    0x95, 0x01,       //   Report Count (1)
    0x75, 0x08,       //   Report Size (8)
    0x81, 0x01,       //   Input (Constant)
    0x95, 0x05,       //   Report Count (5)
    0x75, 0x01,       //   Report Size (1)
    0x05, 0x08,       //   Usage Page (LEDs)
    0x19, 0x01,       //   Usage Min (1)
    0x29, 0x05,       //   Usage Max (5)
    0x91, 0x02,       //   Output (Data, Variable, Absolute)
    0x95, 0x01,       //   Report Count (1)
    0x75, 0x03,       //   Report Size (3)
    0x91, 0x01,       //   Output (Constant)
    0x95, 0x06,       //   Report Count (6)
    0x75, 0x08,       //   Report Size (8)
    0x15, 0x00,       //   Logical Min (0)
    0x25, 0x65,       //   Logical Max (101)
    0x05, 0x07,       //   Usage Page (Key Codes)
    0x19, 0x00,       //   Usage Min (0)
    0x29, 0x65,       //   Usage Max (101)
    0x81, 0x00,       //   Input (Data, Array)
    0xC0,             // End Collection

    0x05, 0x0C,       // Usage Page (Consumer)
    0x09, 0x01,       // Usage (Consumer Control)
    0xA1, 0x01,       // Collection (Application)
    0x85, 0x02,       //   Report ID (2)
    0x15, 0x00,       //   Logical Minimum (0)
    0x26, 0xFF, 0x03, //   Logical Maximum (1023)
    0x19, 0x00,       //   Usage Minimum (0)
    0x2A, 0xFF, 0x03, //   Usage Maximum (1023)
    0x75, 0x10,       //   Report Size (16)
    0x95, 0x01,       //   Report Count (1)
    0x81, 0x00,       //   Input (Data, Array)
    0xC0              // End Collection
};

// 配置描述符（9 + 9 + 9 + 7 + 7 = 41 字节）
static const uint8_t CfgDesc[] = {
    // Configuration
    0x09,       // bLength
    0x02,       // bDescriptorType (Configuration)
    0x29, 0x00, // wTotalLength = 41
    0x01,       // bNumInterfaces = 1
    0x01,       // bConfigurationValue = 1
    0x00,       // iConfiguration
    0x80,       // bmAttributes（总线供电）
    0x32,       // bMaxPower = 100mA

    // Interface 0（HID 键盘，Boot 接口）
    0x09,       // bLength
    0x04,       // bDescriptorType (Interface)
    0x00,       // bInterfaceNumber = 0
    0x00,       // bAlternateSetting
    0x02,       // bNumEndpoints = 2
    0x03,       // bInterfaceClass = HID
    0x01,       // bInterfaceSubClass = Boot Interface
    0x01,       // bInterfaceProtocol = Keyboard
    0x00,       // iInterface

    // HID Descriptor
    0x09,       // bLength
    0x21,       // bDescriptorType (HID)
    0x11, 0x01, // bcdHID 1.11
    0x00,       // bCountryCode
    0x01,       // bNumDescriptors
    0x22,       // bDescriptorType = Report
    (uint8_t)sizeof(HIDReportDesc), (uint8_t)(sizeof(HIDReportDesc) >> 8), // wDescriptorLength

    // Endpoint 1 IN（中断输入：键盘/Consumer 报告）
    0x07,       // bLength
    0x05,       // bDescriptorType (Endpoint)
    0x81,       // bEndpointAddress = EP1 IN
    0x03,       // bmAttributes = Interrupt
    0x10, 0x00, // wMaxPacketSize = 16
    0x0A,       // bInterval = 10ms

    // Endpoint 1 OUT（中断输出：LED 报告）
    0x07,       // bLength
    0x05,       // bDescriptorType (Endpoint)
    0x01,       // bEndpointAddress = EP1 OUT
    0x03,       // bmAttributes = Interrupt
    0x08, 0x00, // wMaxPacketSize = 8
    0x0A        // bInterval = 10ms
};

// 字符串描述符（语言 ID 0x0409 美式英语）
static const uint8_t StrDesc0[] = {
    0x04, 0x03, 0x09, 0x04
};
// 厂商
static const uint8_t StrDesc1[] = {
    16, 0x03,
    'T', 0, 'S', 0, ' ', 0, 'K', 0, 'e', 0, 'y', 0, 'b', 0
};
// 产品
static const uint8_t StrDesc2[] = {
    24, 0x03,
    'T', 0, 'S', 0, ' ', 0, 'K', 0, 'e', 0, 'y', 0, 'b', 0, 'o', 0, 'a', 0, 'r', 0, 'd', 0
};
// 序列号
static const uint8_t StrDesc3[] = {
    10, 0x03,
    '0', 0, '0', 0, '0', 0, '1', 0
};

/*********************************************************************
 * 运行状态（部分由 ISR 写、主循环读，需 volatile）
 */
// USB 是否已被主机 SET_CONFIGURATION 配置
static volatile uint8_t usb_configured = 0;
// USB 是否处于挂起（无 SOF）/拔出
static volatile uint8_t usb_suspended = 0;
// 当前 HID 协议模式（Boot/Report），由 SET_PROTOCOL 设置
static volatile uint8_t usb_protocol = USB_HID_PROTOCOL_REPORT;
// 主机下发的 LED 状态（CapsLock/NumLock 等）
static volatile uint8_t usb_led_state = 0;
// SET_IDLE 设定的空闲速率
static volatile uint8_t usb_idle_rate = 0;

// 缓存的待补发键盘报告（EP1 忙时暂存，待空闲后由 USBKbd_Task 补发）
static keyboard_report_t s_pending_kbd;
static uint8_t s_kbd_dirty = 0;

/*********************************************************************
 * EP0 控制读传输状态（多包发送支持，描述符可能 > 64 字节）
 */
static const uint8_t *ep0_tx_ptr;    // 待发送数据指针
static uint16_t       ep0_tx_remain; // 剩余字节数
static uint8_t        ep0_need_zlp;  // 是否需要零长度包收尾
static uint8_t        ep0_rx_set_report; // SET_REPORT 等待 EP0 OUT 数据

// SET_ADDRESS 延迟切换：USB 规范要求设备在状态阶段完成后才切换地址。
// CH583 的 R8_USB_DEV_AD 无使能位、写入即生效，所以不能在 SETUP 里立即写，
// 必须缓存地址、等状态 IN 完成（主机 ACK 后）再写。
static volatile uint8_t s_set_addr_pending = 0;
static uint8_t          s_pending_addr = 0;

/*********************************************************************
 * 调试计数器（ISR 写、主循环读，用于排查 USB 枚举/中断时序）
 * ISR 里不调用 printf，只递增计数；USBKbd_Task 检测变化后打印
 */
static volatile uint16_t dbg_isr_cnt     = 0; // USB_DevTransProcess 进入次数
static volatile uint16_t dbg_bus_rst_cnt = 0; // 总线复位次数
static volatile uint16_t dbg_suspend_cnt = 0; // 挂起次数
static volatile uint16_t dbg_setup_cnt   = 0; // SETUP 包次数
static volatile uint16_t dbg_set_cfg_cnt = 0; // SET_CONFIGURATION 次数
static volatile uint8_t  dbg_last_req_type = 0; // 最近一次 SETUP 的 bRequestType
static volatile uint8_t  dbg_last_req      = 0; // 最近一次 SETUP 的 bRequest
static volatile uint16_t dbg_last_wValue   = 0; // 最近一次 SETUP 的 wValue
// 主循环上次打印时的快照（初始化为 0xFFFF 以保证首次必打）
static uint16_t dbg_prev_isr     = 0xFFFF;
static uint16_t dbg_prev_rst     = 0xFFFF;
static uint16_t dbg_prev_suspend = 0xFFFF;
static uint16_t dbg_prev_setup   = 0xFFFF;
static uint16_t dbg_prev_cfg     = 0xFFFF;
// 上次采样的 DP/DM 引脚电平（只读位），用于检测 USB 线插入是否带来电平变化
static uint8_t  dbg_prev_dpdm    = 0xFF;
// 上次的 usb_configured 状态，用于检测枚举完成/断开转换
static uint8_t  dbg_prev_configured = 0xFF;

/*********************************************************************
 * 局部函数
 */
static void ep0_start_tx(const uint8_t *data, uint16_t data_len, uint16_t wLength);
static void ep0_prepare_next_in(void);
static void usb_reset_endpoints(void);

/*********************************************************************
 * @fn      ep0_start_tx
 *
 * @brief   启动一次 EP0 控制读传输（设备到主机），并发送第一个数据包。
 *          支持描述符长度超过 64 字节的多包发送。
 */
static void ep0_start_tx(const uint8_t *data, uint16_t data_len, uint16_t wLength)
{
    uint16_t send_total;

    send_total = (data_len < wLength) ? data_len : wLength;
    ep0_tx_ptr = data;
    ep0_tx_remain = send_total;
    // 当发送总量恰为 64 整数倍且小于主机请求长度时，需补一个零长度包表示结束
    ep0_need_zlp = (send_total > 0 && (send_total % 64 == 0) && (send_total < wLength)) ? 1 : 0;
    ep0_prepare_next_in();
}

/*********************************************************************
 * @fn      ep0_prepare_next_in
 *
 * @brief   准备 EP0 IN 的下一包数据；若无更多数据则进入状态阶段。
 *          在 SETUP 处理后及每次 EP0 IN 完成中断中调用。
 */
static void ep0_prepare_next_in(void)
{
    uint16_t n;

    if(ep0_tx_remain > 0)
    {
        n = (ep0_tx_remain > 64) ? 64 : ep0_tx_remain;
        tmos_memcpy(pEP0_DataBuf, ep0_tx_ptr, n);
        ep0_tx_ptr += n;
        ep0_tx_remain -= n;
        R8_UEP0_T_LEN = n;
        // EP0 无自动翻转（RB_UEP_AUTO_TOG 仅对 EP1/2/3 生效），
        // 必须保留 T_TOG：SETUP 时设为 DATA1，每次 IN 完成后由 ISR 翻转
        R8_UEP0_CTRL = (R8_UEP0_CTRL & RB_UEP_T_TOG) | UEP_T_RES_ACK;
    }
    else if(ep0_need_zlp)
    {
        ep0_need_zlp = 0;
        R8_UEP0_T_LEN = 0;
        R8_UEP0_CTRL = (R8_UEP0_CTRL & RB_UEP_T_TOG) | UEP_T_RES_ACK;
    }
    else
    {
        // 数据已发完，准备接收主机的状态 OUT（控制读的状态阶段始终为 DATA1）
        R8_UEP0_T_LEN = 0;
        R8_UEP0_CTRL = RB_UEP_R_TOG | UEP_R_RES_ACK | UEP_T_RES_NAK;
    }
}

/*********************************************************************
 * @fn      usb_reset_endpoints
 *
 * @brief   USB 总线复位后重新初始化各端点控制寄存器与状态。
 */
static void usb_reset_endpoints(void)
{
    R8_USB_DEV_AD = 0x00;
    R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
    R8_UEP1_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK | RB_UEP_AUTO_TOG;
    usb_configured = 0;
    usb_suspended = 0;
    ep0_tx_remain = 0;
    ep0_need_zlp = 0;
    ep0_rx_set_report = 0;
    s_kbd_dirty = 0;
    s_set_addr_pending = 0; // 清除待切换地址，总线复位后回到地址 0
}

/*********************************************************************
 * 公共函数
 */

/*********************************************************************
 * @fn      USBKbd_Init
 */
void USBKbd_Init(void)
{
    PRINT("[USBKbd] init start (USB1 controller, PB11=UD+ PB10=UD-)\n");
    pEP0_RAM_Addr = EP0_RAM;
    pEP1_RAM_Addr = EP1_RAM;
    PRINT("[USBKbd] RAM cfg EP0=%08x EP1=%08x\n", (uint32_t)pEP0_RAM_Addr, (uint32_t)pEP1_RAM_Addr);

    USB_DeviceInit();
    PRINT("[USBKbd] DeviceInit done CTRL=%02x UDEV=%02x PIN_IE=%04x\n",
          R8_USB_CTRL, R8_UDEV_CTRL, R16_PIN_ANALOG_IE);

    usb_reset_endpoints();
    PRINT("[USBKbd] ep reset UEP0=%02x UEP1=%02x INT_EN=%02x\n",
          R8_UEP0_CTRL, R8_UEP1_CTRL, R8_USB_INT_EN);

    PFIC_EnableIRQ(USB_IRQn);
    PRINT("[USBKbd] init ok, waiting for host enumeration\n");
}

/*********************************************************************
 * @fn      USBKbd_IsConfigured
 */
uint8_t USBKbd_IsConfigured(void)
{
    return usb_configured;
}

/*********************************************************************
 * @fn      USBKbd_IsSuspended
 */
uint8_t USBKbd_IsSuspended(void)
{
    return usb_suspended;
}

/*********************************************************************
 * @fn      USBKbd_SendKeyboard
 */
uint8_t USBKbd_SendKeyboard(const keyboard_report_t *rpt)
{
    uint8_t *buf;
    uint8_t i;

    if(!usb_configured || usb_suspended)
    {
        return 1;
    }

    if(!EP1_GetINSta())
    {
        // EP1 有数据待发（T_RES=ACK，上一包尚未被主机取走），缓存报告待补发
        s_pending_kbd = *rpt;
        s_kbd_dirty = 1;
        return 2;
    }

    buf = pEP1_IN_DataBuf;
    if(usb_protocol == USB_HID_PROTOCOL_BOOT)
    {
        buf[0] = rpt->modifier;
        buf[1] = 0;
        for(i = 0; i < 6; i++)
        {
            buf[2 + i] = (rpt->key_count > i) ? rpt->keys[i] : 0;
        }
        DevEP1_IN_Deal(USB_KBD_BOOT_RPT_LEN);
    }
    else
    {
        buf[0] = HID_RPT_ID_KEY_IN; // Report ID = 1
        buf[1] = rpt->modifier;
        buf[2] = 0;
        for(i = 0; i < 6; i++)
        {
            buf[3 + i] = (rpt->key_count > i) ? rpt->keys[i] : 0;
        }
        DevEP1_IN_Deal(USB_KBD_REPORT_RPT_LEN);
    }
    return 0;
}

/*********************************************************************
 * @fn      USBKbd_SendConsumer
 */
uint8_t USBKbd_SendConsumer(uint16_t consumer_code)
{
    uint8_t *buf;

    if(!usb_configured || usb_suspended)
    {
        return 1;
    }
    // Boot 协议下不支持 Consumer 报告，忽略
    if(usb_protocol == USB_HID_PROTOCOL_BOOT)
    {
        return 0;
    }
    if(!EP1_GetINSta())
    {
        // EP1 有数据待发，Consumer 为瞬时键，直接丢弃
        return 2;
    }

    buf = pEP1_IN_DataBuf;
    buf[0] = HID_RPT_ID_CONSUMER_IN; // Report ID = 2
    buf[1] = LO_UINT16(consumer_code);
    buf[2] = HI_UINT16(consumer_code);
    DevEP1_IN_Deal(USB_CONSUMER_RPT_LEN);
    return 0;
}

/*********************************************************************
 * @fn      USBKbd_Task
 *
 * @brief   主循环轮询：根据 USB 枚举/挂起状态切换传输通道，并补发缓存的键盘报告。
 */
void USBKbd_Task(void)
{
    uint8_t want_usb;
    uint8_t *buf;
    uint8_t i;
    uint16_t isr, rst, susp, setup, cfg;

    // 读取 ISR 计数快照（volatile 多次读取可能变化，先存局部变量）
    isr   = dbg_isr_cnt;
    rst   = dbg_bus_rst_cnt;
    susp  = dbg_suspend_cnt;
    setup = dbg_setup_cnt;
    cfg   = dbg_set_cfg_cnt;

    // 枚举完成/断开转换时打印一次性提示
    if(usb_configured != dbg_prev_configured)
    {
        if(usb_configured && dbg_prev_configured != 0xFF)
        {
            PRINT("[USBKbd] ENUM OK: cfg=%d setup=%d rst=%d susp=%d\n",
                  cfg, setup, rst, susp);
        }
        else if(!usb_configured && dbg_prev_configured == 1)
        {
            PRINT("[USBKbd] DISCONNECTED: rst=%d susp=%d, resuming BLE\n", rst, susp);
        }
        dbg_prev_configured = usb_configured;
        // 状态转换时刷新快照，避免转换后立刻打印一坨计数变化
        dbg_prev_isr     = isr;
        dbg_prev_rst     = rst;
        dbg_prev_suspend = susp;
        dbg_prev_setup   = setup;
        dbg_prev_cfg     = cfg;
    }

    // 枚举阶段（未配置）才打印中断计数汇总和 DP/DM 电平变化，
    // 配置成功后这些是正常 USB 通信，无需打印
    if(!usb_configured)
    {
        if(isr != dbg_prev_isr || rst != dbg_prev_rst || susp != dbg_prev_suspend ||
           setup != dbg_prev_setup || cfg != dbg_prev_cfg)
        {
            PRINT("[USBKbd] isr=%d rst=%d susp=%d setup=%d cfg=%d cfgFlag=%d suspFlag=%d",
                  isr, rst, susp, setup, cfg, usb_configured, usb_suspended);
            if(setup != dbg_prev_setup)
            {
                PRINT(" | lastSETUP rt=%02x req=%02x val=%04x\n",
                      dbg_last_req_type, dbg_last_req, dbg_last_wValue);
            }
            else
            {
                PRINT("\n");
            }
            dbg_prev_isr     = isr;
            dbg_prev_rst     = rst;
            dbg_prev_suspend = susp;
            dbg_prev_setup   = setup;
            dbg_prev_cfg     = cfg;
        }

        // DP/DM 电平变化仅在枚举阶段打印
        {
            uint8_t dpdm = R8_UDEV_CTRL & (RB_UD_DP_PIN | RB_UD_DM_PIN);
            if(dpdm != dbg_prev_dpdm)
            {
                PRINT("[USBKbd] DP/DM change DP=%d DM=%d UDEV=%02x\n",
                      (dpdm & RB_UD_DP_PIN) ? 1 : 0, (dpdm & RB_UD_DM_PIN) ? 1 : 0, R8_UDEV_CTRL);
                dbg_prev_dpdm = dpdm;
            }
        }
    }

    want_usb = (usb_configured && !usb_suspended) ? 1 : 0;

    if(want_usb && Transport_GetActive() != TRANSPORT_USB)
    {
        Transport_SetActive(TRANSPORT_USB);
    }
    else if(!want_usb && Transport_GetActive() == TRANSPORT_USB)
    {
        Transport_SetActive(TRANSPORT_BLE);
    }

    // EP1 空闲（T_RES=NAK，上一包已被主机取走）时补发缓存的键盘报告
    if(s_kbd_dirty && usb_configured && !usb_suspended && EP1_GetINSta())
    {
        buf = pEP1_IN_DataBuf;
        if(usb_protocol == USB_HID_PROTOCOL_BOOT)
        {
            buf[0] = s_pending_kbd.modifier;
            buf[1] = 0;
            for(i = 0; i < 6; i++)
            {
                buf[2 + i] = (s_pending_kbd.key_count > i) ? s_pending_kbd.keys[i] : 0;
            }
            DevEP1_IN_Deal(USB_KBD_BOOT_RPT_LEN);
        }
        else
        {
            buf[0] = HID_RPT_ID_KEY_IN;
            buf[1] = s_pending_kbd.modifier;
            buf[2] = 0;
            for(i = 0; i < 6; i++)
            {
                buf[3 + i] = (s_pending_kbd.key_count > i) ? s_pending_kbd.keys[i] : 0;
            }
            DevEP1_IN_Deal(USB_KBD_REPORT_RPT_LEN);
        }
        s_kbd_dirty = 0;
    }
}

/*********************************************************************
 * USB 设备事务处理（由 USB_IRQHandler 调用，注意保持简短）
 *********************************************************************/

/*********************************************************************
 * @fn      USB_DevTransProcess
 *
 * @brief   USB 设备端点事务处理：处理 SETUP 建包、IN/OUT 传输完成、
 *          总线复位与挂起。由 USB 中断服务程序调用。
 */
void USB_DevTransProcess(void)
{
    uint8_t  intflag;
    uint8_t  token;
    uint8_t  ep;
    uint8_t  chtype;
    uint8_t  err;
    uint16_t wValue;
    uint16_t wLength;
    uint16_t dlen;
    const uint8_t *pDescr;

    intflag = R8_USB_INT_FG;
    dbg_isr_cnt++;

    if(intflag & RB_UIF_TRANSFER)
    {
        token = R8_USB_INT_ST & MASK_UIS_TOKEN;
        ep = R8_USB_INT_ST & MASK_UIS_ENDP;

        if(token == UIS_TOKEN_SETUP)
        {
            // SETUP：复位 EP0 数据切换到 DATA1，准备应答
            R8_UEP0_CTRL = RB_UEP_R_TOG | RB_UEP_T_TOG | UEP_R_RES_ACK | UEP_T_RES_ACK;
            ep0_tx_remain = 0;
            ep0_need_zlp = 0;
            ep0_rx_set_report = 0;

            chtype = pSetupReqPak->bRequestType & USB_REQ_TYP_MASK;
            wValue = pSetupReqPak->wValue;
            wLength = pSetupReqPak->wLength;

            // 记录最近一次 SETUP 信息，供主循环打印排查枚举流程
            dbg_setup_cnt++;
            dbg_last_req_type = pSetupReqPak->bRequestType;
            dbg_last_req = pSetupReqPak->bRequest;
            dbg_last_wValue = pSetupReqPak->wValue;
            err = 0;
            pDescr = NULL;
            dlen = 0;

            if(chtype == USB_REQ_TYP_STANDARD)
            {
                switch(pSetupReqPak->bRequest)
                {
                    case USB_GET_DESCRIPTOR:
                        switch(wValue >> 8)
                        {
                            case USB_DESCR_TYP_DEVICE:
                                pDescr = DevDesc;
                                dlen = sizeof(DevDesc);
                                break;
                            case USB_DESCR_TYP_CONFIG:
                                pDescr = CfgDesc;
                                dlen = sizeof(CfgDesc);
                                break;
                            case USB_DESCR_TYP_STRING:
                                switch(wValue & 0xFF)
                                {
                                    case 0: pDescr = StrDesc0; dlen = sizeof(StrDesc0); break;
                                    case 1: pDescr = StrDesc1; dlen = sizeof(StrDesc1); break;
                                    case 2: pDescr = StrDesc2; dlen = sizeof(StrDesc2); break;
                                    case 3: pDescr = StrDesc3; dlen = sizeof(StrDesc3); break;
                                    default: err = 0xFF; break;
                                }
                                break;
                            case USB_DESCR_TYP_HID:
                                pDescr = &CfgDesc[HID_DESC_OFFSET_IN_CFG];
                                dlen = 9;
                                break;
                            case USB_DESCR_TYP_REPORT:
                                pDescr = HIDReportDesc;
                                dlen = sizeof(HIDReportDesc);
                                break;
                            default:
                                err = 0xFF;
                                break;
                        }
                        if(!err && pDescr != NULL)
                        {
                            ep0_start_tx(pDescr, dlen, wLength);
                        }
                        else if(!err)
                        {
                            err = 0xFF;
                        }
                        break;

                    case USB_SET_ADDRESS:
                        // 不在此处立即写 R8_USB_DEV_AD（写入即生效），
                        // 否则设备在发状态 IN 之前就切到新地址，
                        // 主机向旧地址发的 IN 令牌得不到应答 → 枚举失败。
                        // 缓存地址，等状态 IN 完成后再写。
                        s_pending_addr = (uint8_t)(wValue & 0xFF);
                        s_set_addr_pending = 1;
                        R8_UEP0_T_LEN = 0;
                        // 状态 IN：控制写无数据阶段，状态包始终为 DATA1
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                        break;

                    case USB_GET_CONFIGURATION:
                        pEP0_DataBuf[0] = usb_configured;
                        ep0_start_tx(pEP0_DataBuf, 1, wLength);
                        break;

                    case USB_SET_CONFIGURATION:
                        usb_configured = 1;
                        usb_suspended = 0;
                        dbg_set_cfg_cnt++;
                        R8_UEP1_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK | RB_UEP_AUTO_TOG;
                        R8_UEP0_T_LEN = 0;
                        // 状态 IN：控制写无数据阶段，状态包始终为 DATA1
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                        break;

                    case USB_GET_INTERFACE:
                        pEP0_DataBuf[0] = 0;
                        ep0_start_tx(pEP0_DataBuf, 1, wLength);
                        break;

                    case USB_GET_STATUS:
                        pEP0_DataBuf[0] = 0;
                        pEP0_DataBuf[1] = 0;
                        ep0_start_tx(pEP0_DataBuf, 2, wLength);
                        break;

                    case USB_CLEAR_FEATURE:
                    case USB_SET_FEATURE:
                        // 仅接受，不处理
                        R8_UEP0_T_LEN = 0;
                        // 状态 IN：控制写无数据阶段，状态包始终为 DATA1
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                        break;

                    default:
                        err = 0xFF;
                        break;
                }
            }
            else if(chtype == USB_REQ_TYP_CLASS)
            {
                switch(pSetupReqPak->bRequest)
                {
                    case HID_GET_REPORT:
                        // 返回当前键盘报告首字节（足够 BIOS 探测）
                        if(usb_protocol == USB_HID_PROTOCOL_BOOT)
                        {
                            pEP0_DataBuf[0] = 0;
                        }
                        else
                        {
                            pEP0_DataBuf[0] = HID_RPT_ID_KEY_IN;
                        }
                        ep0_start_tx(pEP0_DataBuf, 1, wLength);
                        break;

                    case HID_SET_REPORT:
                        // 等待 EP0 OUT 接收 LED 输出报告（控制写数据阶段首包为 DATA1）
                        ep0_rx_set_report = 1;
                        R8_UEP0_T_LEN = 0;
                        R8_UEP0_CTRL = RB_UEP_R_TOG | UEP_R_RES_ACK | UEP_T_RES_NAK;
                        break;

                    case HID_GET_IDLE:
                        pEP0_DataBuf[0] = usb_idle_rate;
                        ep0_start_tx(pEP0_DataBuf, 1, wLength);
                        break;

                    case HID_SET_IDLE:
                        usb_idle_rate = (uint8_t)(wValue >> 8);
                        R8_UEP0_T_LEN = 0;
                        // 状态 IN：控制写无数据阶段，状态包始终为 DATA1
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                        break;

                    case HID_GET_PROTOCOL:
                        pEP0_DataBuf[0] = usb_protocol;
                        ep0_start_tx(pEP0_DataBuf, 1, wLength);
                        break;

                    case HID_SET_PROTOCOL:
                        usb_protocol = (uint8_t)(wValue & 0xFF);
                        R8_UEP0_T_LEN = 0;
                        // 状态 IN：控制写无数据阶段，状态包始终为 DATA1
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                        break;

                    default:
                        err = 0xFF;
                        break;
                }
            }
            else
            {
                err = 0xFF;
            }

            if(err)
            {
                ep0_tx_remain = 0;
                ep0_need_zlp = 0;
                ep0_rx_set_report = 0;
                R8_UEP0_T_LEN = 0;
                R8_UEP0_CTRL = UEP_T_RES_STALL | UEP_R_RES_STALL;
            }
        }
        else if(token == UIS_TOKEN_IN)
        {
            switch(ep)
            {
                case 0:
                    // EP0 IN：控制读的下一包，或控制写/无数据请求的状态完成
                    if(ep0_rx_set_report == 0)
                    {
                        // SET_ADDRESS 的状态 IN 已被主机 ACK，此时才切换地址
                        if(s_set_addr_pending)
                        {
                            R8_USB_DEV_AD = s_pending_addr;
                            s_set_addr_pending = 0;
                        }
                        // EP0 无自动翻转，每次 IN 成功后手动翻转 T_TOG（DATA1→DATA0→DATA1...）
                        R8_UEP0_CTRL ^= RB_UEP_T_TOG;
                        ep0_prepare_next_in();
                    }
                    else
                    {
                        // SET_REPORT 状态 IN 已发，回到空闲
                        ep0_rx_set_report = 0;
                        R8_UEP0_T_LEN = 0;
                        R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
                    }
                    break;

                case 1:
                    // EP1 IN 完成：回到 NAK，等待下一次上报
                    R8_UEP1_CTRL = (R8_UEP1_CTRL & ~MASK_UEP_T_RES) | UEP_T_RES_NAK;
                    break;

                default:
                    break;
            }
        }
        else if(token == UIS_TOKEN_OUT)
        {
            switch(ep)
            {
                case 0:
                    if(ep0_rx_set_report)
                    {
                        // SET_REPORT 的 LED 输出数据
                        if(R8_USB_RX_LEN >= 1)
                        {
                            usb_led_state = pEP0_DataBuf[0];
                        }
                        ep0_rx_set_report = 0;
                        // 状态 IN：控制写的状态包始终为 DATA1
                        R8_UEP0_T_LEN = 0;
                        R8_UEP0_CTRL = RB_UEP_T_TOG | UEP_T_RES_ACK;
                    }
                    else
                    {
                        // 控制读的状态 OUT，回到空闲
                        R8_UEP0_T_LEN = 0;
                        R8_UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
                    }
                    break;

                case 1:
                    DevEP1_OUT_Deal(R8_USB_RX_LEN);
                    R8_UEP1_CTRL = (R8_UEP1_CTRL & ~MASK_UEP_R_RES) | UEP_R_RES_ACK;
                    break;

                default:
                    break;
            }
        }

        R8_USB_INT_FG = RB_UIF_TRANSFER; // 清传输完成标志
    }

    if(intflag & RB_UIF_BUS_RST)
    {
        dbg_bus_rst_cnt++;
        usb_reset_endpoints();
        R8_USB_INT_FG = RB_UIF_BUS_RST;
    }

    if(intflag & RB_UIF_SUSPEND)
    {
        dbg_suspend_cnt++;
        if(R8_USB_MIS_ST & RB_UMS_SUSPEND)
        {
            usb_suspended = 1;
            usb_configured = 0;
        }
        else
        {
            usb_suspended = 0; // 唤醒
        }
        R8_USB_INT_FG = RB_UIF_SUSPEND;
    }
}

/*********************************************************************
 * @fn      DevEP1_OUT_Deal
 *
 * @brief   EP1 OUT 端点下发数据处理：接收主机 LED 输出报告。
 */
void DevEP1_OUT_Deal(uint8_t l)
{
    if(l >= 1)
    {
        usb_led_state = pEP1_OUT_DataBuf[0];
    }
}

/*********************************************************************
 * @fn      USB_IRQHandler
 *
 * @brief   USB 中断服务程序。底层 USB 模块置标志后调用 USB_DevTransProcess。
 */
__INTERRUPT
__HIGH_CODE
void USB_IRQHandler(void)
{
    USB_DevTransProcess();
}

/*********************************************************************
*********************************************************************/
