/********************************** (C) COPYRIGHT *******************************
 * File Name          : keymap.c
 * Author             : ZML
 * Version            : V1.0
 * Date               : 2026/05/27
 Description        : 键盘矩阵扫描驱动和键映射
 *******************************************************************************/

#include "CONFIG.h"
#include "keymap.h"
#include "hiddev.h"

// GPIOA
static const uint16_t matrix_row_pins[MATRIX_ROWS] = {
    GPIO_Pin_3, GPIO_Pin_2, GPIO_Pin_1, GPIO_Pin_0, GPIO_Pin_6, GPIO_Pin_5, GPIO_Pin_4, GPIO_Pin_7
};

// GPIOB
static const uint32_t matrix_col_pins[MATRIX_COLS] = {
    GPIO_Pin_18, GPIO_Pin_19, GPIO_Pin_20, GPIO_Pin_21, GPIO_Pin_0, GPIO_Pin_1, GPIO_Pin_2, GPIO_Pin_3,
    GPIO_Pin_4, GPIO_Pin_5, GPIO_Pin_6, GPIO_Pin_7, GPIO_Pin_9, GPIO_Pin_8, GPIO_Pin_16, GPIO_Pin_17 
};

const uint8_t keymap_normal[MATRIX_ROWS][MATRIX_COLS] = {
    // Col: 1      6      11     12     13     14     15     16     17     18     19     20     21     22     23     24
    {HID_KEYBOARD_RIGHT_ARROW, HID_KEYBOARD_DOWN_ARROW, 0, HID_KEYBOARD_LEFT_ARROW, HID_KEYBOARD_DOT, 0, 0, HID_KEYBOARD_B, HID_KEYBOARD_V, 0, 0, 0, 0, 0, 0, 0}, // Row 2
    {0, HID_KEYBOARD_SPACEBAR, 0, HID_KEYBOARD_UP_ARROW, 0, 0, 0, HID_KEYBOARD_H, HID_KEYBOARD_G, 0, 0, 0, 0, 0, 0, HID_KEYBOARD_LEFT_GUI}, // Row 3, 注将Menu修改为Win键 HID_KEYBOARD_APPLICATION
    {0, 0, KEY_MOD_RSHIFT, 0, HID_KEYBOARD_SEMI_COLON, HID_KEYBOARD_COMMA, HID_KEYBOARD_M, HID_KEYBOARD_N, 0, HID_KEYBOARD_C, HID_KEYBOARD_X, HID_KEYBOARD_Z, 0, 0, 0, 0}, // Row 4
    {0, 0, 0, 0, HID_KEYBOARD_RETURN, HID_KEYBOARD_L, HID_KEYBOARD_K, HID_KEYBOARD_J, HID_KEYBOARD_F, HID_KEYBOARD_D, HID_KEYBOARD_S, HID_KEYBOARD_A, 0, 0, 0, 0 /*FN*/}, // Row 5
    {0, 0, HID_KEYBOARD_DELETE, 0, HID_KEYBOARD_FWD_SLASH, 0, HID_KEYBOARD_BACK_SLASH, HID_KEYBOARD_Y, HID_KEYBOARD_T, 0, HID_KEYBOARD_CAPS_LOCK, HID_KEYBOARD_TAB, 0, KEY_MOD_LSHIFT, KEY_MOD_LALT, 0}, // Row 7
    {0, 0, 0, 0, HID_KEYBOARD_P, HID_KEYBOARD_U, HID_KEYBOARD_I, HID_KEYBOARD_O, HID_KEYBOARD_R, HID_KEYBOARD_E, HID_KEYBOARD_W, HID_KEYBOARD_Q, 0, 0, 0, 0}, // Row 8
    {0, 0, 0, 0, HID_KEYBOARD_0, HID_KEYBOARD_9, HID_KEYBOARD_8, HID_KEYBOARD_7, HID_KEYBOARD_4, HID_KEYBOARD_3, HID_KEYBOARD_2, HID_KEYBOARD_1, 0, 0, 0, 0}, // Row 9
    {0, 0, 0, 0, HID_KEYBOARD_MINUS, 0, HID_KEYBOARD_EQUAL, HID_KEYBOARD_6, HID_KEYBOARD_5, 0, 0, HID_KEYBOARD_ESCAPE, KEY_MOD_LCTRL, 0, 0, 0}  // Row 10
};

const uint8_t keymap_fn[MATRIX_ROWS][MATRIX_COLS] = {
    {HID_KEYBOARD_END, HID_KEYBOARD_PAGE_DOWN, 0, HID_KEYBOARD_HOME, KEY_SHIFT_FLAG | HID_KEYBOARD_RIGHT_BRKT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, HID_KEYBOARD_PAGE_UP, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, KEY_SHIFT_FLAG | HID_KEYBOARD_SGL_QUOTE, KEY_SHIFT_FLAG | HID_KEYBOARD_LEFT_BRKT, HID_KEYBOARD_RIGHT_BRKT, HID_KEYBOARD_LEFT_BRKT, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, HID_KEYBOARD_SGL_QUOTE, HID_KEYBOARD_GRV_ACCENT, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, KEY_SHIFT_FLAG | HID_KEYBOARD_GRV_ACCENT, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

const uint16_t consumer_key_table[] = {
    0x00E2,
    0x00E9,
    0x00EA,
    0x00CD,
    0x00B5,
    0x00B6,
    0x00B7,
    0x0223,
    0x018A,
    0x0192,
    0x0194,
    0x0221,
    0x0032,
};

static uint16_t matrix_current[MATRIX_ROWS];
static uint8_t debounce_counter[MATRIX_ROWS][MATRIX_COLS];
static uint8_t matrix_changed;
static uint16_t scan_dbg_cnt;

static uint8_t read_col_pin(uint8_t col)
{
    return (R32_PB_PIN & matrix_col_pins[col]) ? 1 : 0;
}

void KeyMatrix_Init(void)
{
    uint8_t i;

    PRINT("KeyMatrix_Init OK\n");

    for(i = 0; i < MATRIX_ROWS; i++)
    {
        GPIOA_ModeCfg(matrix_row_pins[i], GPIO_ModeOut_PP_5mA);
        R32_PA_OUT |= matrix_row_pins[i];
    }

    for(i = 0; i < MATRIX_COLS; i++)
    {
        GPIOB_ModeCfg(matrix_col_pins[i], GPIO_ModeIN_PU);
    }

    tmos_memset(matrix_current, 0, sizeof(matrix_current));
    tmos_memset(debounce_counter, 0, sizeof(debounce_counter));
    matrix_changed = 0;
    scan_dbg_cnt = 0;
}

/*********************************************************************
 * @fn      KeyMatrix_Scan
 *
 * @brief   执行一次完整的键盘矩阵扫描.
 *          该函数采用逐行扫描法，并包含软件消抖逻辑.
 *
 * @return  无
 */
void KeyMatrix_Scan(void)
{
    uint8_t row, col;
    uint16_t cur_row_state;
    uint8_t bit_val;
    uint8_t prev_bit;
    uint8_t changed = 0;

    scan_dbg_cnt++; // 调试用的扫描计数器

    // 循环遍历矩阵的每一行
    for(row = 0; row < MATRIX_ROWS; row++)
    {
        // 1. 激活当前行：将当前行对应的GPIOA引脚电平拉低
        R32_PA_CLR |= matrix_row_pins[row];

        // 短暂延时，等待引脚电平稳定
        DelayUs(5);

        // 2. 读取所有列的状态
        cur_row_state = 0; // 用于存储当前行所有按键的瞬时状态
        for(col = 0; col < MATRIX_COLS; col++)
        {
            // 读取列引脚(GPIOB)的电平。如果为0（低电平），说明该按键被按下
            if(read_col_pin(col) == 0)
            {
                // 将当前行状态的对应位置1，表示该列的按键被按下
                cur_row_state |= ((uint16_t)1 << col);
            }
        }

        // 3. 取消激活当前行：将行引脚恢复为高电平，为下一次扫描做准备
        R32_PA_OUT |= matrix_row_pins[row];

        // 调试信息打印
        if(cur_row_state && (scan_dbg_cnt % 500 == 0))
        {
            PRINT("R%d=%d\n", row, cur_row_state);
        }

        // 4. 软件消抖处理
        for(col = 0; col < MATRIX_COLS; col++)
        {
            // 获取当前扫描到的按键状态
            bit_val = (cur_row_state >> col) & 1;
            // 获取上一次稳定后的按键状态
            prev_bit = (matrix_current[row] >> col) & 1;

            // 如果瞬时状态与稳定状态不一致，说明可能发生了按键动作
            if(bit_val != prev_bit)
            {
                // 消抖计数器加1
                debounce_counter[row][col]++;
                // 如果连续检测到多次状态变化，才确认按键状态改变
                if(debounce_counter[row][col] >= DEBOUNCE_COUNT)
                {
                    // 重置消抖计数器
                    debounce_counter[row][col] = 0;
                    // 更新最终的按键状态矩阵
                    if(bit_val)
                        matrix_current[row] |= ((uint16_t)1 << col); // 记录为按下
                    else
                        matrix_current[row] &= ~((uint16_t)1 << col); // 记录为弹起
                    changed = 1; // 标记发生了有效的按键状态变化
                }
            }
            else
            {
                // 如果状态一致，则清零消抖计数器
                debounce_counter[row][col] = 0;
            }
        }
    }

    // 如果本次扫描检测到了有效的按键变化
    if(changed)
    {
        // 设置全局标志位，通知主程序有新的按键报告需要处理
        matrix_changed = 1;
    }

    // 调试信息打印
    if(scan_dbg_cnt % 2500 == 0)
    {
        PRINT("scan %d PA=%d PB=%d\n", scan_dbg_cnt,
              (uint16_t)(R32_PA_PIN & 0x3FFF), (uint16_t)(R32_PB_PIN & 0x0F80));
    }
}

static uint8_t fn_pressed(void)
{
    return (matrix_current[FN_KEY_ROW] & ((uint16_t)1 << FN_KEY_COL)) ? 1 : 0;
}

void KeyMatrix_GetReport(keyboard_report_t *report)
{
    uint8_t row, col;
    uint16_t bit;
    uint8_t key;
    uint8_t fn;

    tmos_memset(report, 0, sizeof(keyboard_report_t));
    fn = fn_pressed();

    for(row = 0; row < MATRIX_ROWS; row++)
    {
        for(col = 0; col < MATRIX_COLS; col++)
        {
            bit = ((uint16_t)1 << col);
            if(!(matrix_current[row] & bit))
                continue;

            if(row == FN_KEY_ROW && col == FN_KEY_COL)
                continue;

            key = fn ? keymap_fn[row][col] : keymap_normal[row][col];

            if(key == 0)
                continue;

            if(IS_MOD_KEY(key))
            {
                PRINT("M%d ", key);
                report->modifier |= (1 << MOD_KEY_BIT(key));
            }
            else if(IS_SHIFT_KEY(key))
            {
                uint8_t actual_key = SHIFT_KEY_CODE(key);
                PRINT("SK%d ", actual_key);
                report->modifier |= (1 << MOD_KEY_BIT(KEY_MOD_LSHIFT));
                if(report->key_count < MAX_KEYS_PER_REPORT)
                {
                    report->keys[report->key_count] = actual_key;
                    report->key_count++;
                }
            }
            else if(IS_CONSUMER_KEY(key))
            {
                uint8_t idx = CONSUMER_KEY_INDEX(key);
                if(idx < sizeof(consumer_key_table) / sizeof(uint16_t))
                {
                    PRINT("C%d ", consumer_key_table[idx]);
                    report->consumer_code = consumer_key_table[idx];
                }
            }
            else
            {
                PRINT("K%d ", key);
                if(report->key_count < MAX_KEYS_PER_REPORT)
                {
                    report->keys[report->key_count] = key;
                    report->key_count++;
                }
            }
        }
    }

    if(report->key_count > 0 || report->modifier > 0 || report->consumer_code > 0)
    {
        PRINT("\nRpt m=%d k=%d c=%d\n",
              report->modifier, report->key_count, report->consumer_code);
    }
}

uint8_t KeyMatrix_HasChange(void)
{
    return matrix_changed;
}

void KeyMatrix_ResetChange(void)
{
    matrix_changed = 0;
}
