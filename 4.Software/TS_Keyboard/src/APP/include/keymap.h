/********************************** (C) COPYRIGHT *******************************
 * File Name          : keymap.h
 * Author             : ZML
 * Version            : V1.0
 * Date               : 2026/05/27
 Description        : 键盘矩阵和键映射定义
 *******************************************************************************/

#ifndef KEYMAP_H
#define KEYMAP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "CONFIG.h"

#define MATRIX_ROWS                 8
#define MATRIX_COLS                 16

#define MATRIX_SCAN_INTERVAL_MS     2
#define DEBOUNCE_COUNT              5

// #define KEY_NONE                    0x00

#define KEY_MOD_LCTRL               0xE0
#define KEY_MOD_LSHIFT              0xE1
#define KEY_MOD_LALT                0xE2
#define KEY_MOD_LGUI                0xE3
#define KEY_MOD_RCTRL               0xE4
#define KEY_MOD_RSHIFT              0xE5
#define KEY_MOD_RALT                0xE6
#define KEY_MOD_RGUI                0xE7
#define IS_MOD_KEY(k)               ((k) >= 0xE0 && (k) <= 0xE7)
#define MOD_KEY_BIT(k)              ((k) - 0xE0)

#define IS_CONSUMER_KEY(k)          ((k) >= 0xF0)
#define CONSUMER_KEY_INDEX(k)       ((k) - 0xF0)

#define KEY_SHIFT_FLAG              0x80
#define IS_SHIFT_KEY(k)             (((k) & 0x80) && !IS_MOD_KEY(k) && !IS_CONSUMER_KEY(k))
#define SHIFT_KEY_CODE(k)           ((k) & 0x7F)

#define CK_NONE                     0x00
#define CK_MUTE                     0xF0
#define CK_VOL_UP                   0xF1
#define CK_VOL_DOWN                 0xF2
#define CK_PLAY_PAUSE               0xF3
#define CK_SCAN_NEXT                0xF4
#define CK_SCAN_PREV                0xF5
#define CK_STOP                     0xF6
#define CK_HOME                     0xF7
#define CK_EMAIL                    0xF8
#define CK_CALC                     0xF9
#define CK_WWW                      0xFA
#define CK_SEARCH                   0xFB
#define CK_SLEEP                    0xFC

#define FN_KEY_ROW                  3
#define FN_KEY_COL                  15

#define MAX_KEYS_PER_REPORT         6

typedef struct {
    uint8_t modifier;
    uint8_t keys[MAX_KEYS_PER_REPORT];
    uint8_t key_count;
    uint16_t consumer_code;
} keyboard_report_t;

extern const uint8_t keymap_normal[MATRIX_ROWS][MATRIX_COLS];
extern const uint8_t keymap_fn[MATRIX_ROWS][MATRIX_COLS];
extern const uint16_t consumer_key_table[];

void KeyMatrix_Init(void);
void KeyMatrix_Scan(void);
void KeyMatrix_GetReport(keyboard_report_t *report);
uint8_t KeyMatrix_HasChange(void);
void KeyMatrix_ResetChange(void);

#ifdef __cplusplus
}
#endif

#endif
