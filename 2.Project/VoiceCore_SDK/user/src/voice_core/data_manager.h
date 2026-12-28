#ifndef _DATA_MANAGER_H_
#define _DATA_MANAGER_H_ 

#include "stdio.h"
#include <stdbool.h>
#include "user_flash.h"
#include "hid.h"

#define NVDATA_AUTO_CLICK_NUM       (1)
#define NVDATA_MACRO_NUM            (1)    
#define NVDATA_COMBO_NUM            (1)

#define MAX_MACRO_STEP  (25)                /* physical-key macro limit */

#define FLASH_ENV_WORKING_ENV   "KEY_ENV_WORKING_ENV"
#define FLASH_ENV_KEY_STANDARD_FLAG "KEY_ENV_STANDARD"
#define FLASH_ENV_KEY_PASSWORD  "KEY_ENV_PASSWORD"
#define FLASH_ENV_KEY_COMBO     "KEY_ENV_COMBO"
#define FLASH_ENV_KEY_MACRO     "KEY_ENV_MACRO"
#define FLASH_ENV_KEY_AUTOCLICK "KEY_ENV_AUTOCLICK"
#define FLASH_ENV_KEY_DISPLAY_MODE "KEY_ENV_DISPLAY_MODE"

/* 每个语音指令自定义动作的存储槽位数（>= uni_nlu_content.h 中的命令数） */
#define VOICE_ACTION_SLOT_MAX   (64)
#define VOICE_ACTION_RECORD_MAX (102)   /* type + count + 50 steps * 2 */
#define MAX_VOICE_MACRO_STEP    (50)
#define VOICE_ACTION_CHUNK_MAX  (48)
#define VOICE_ACTION_SINGLE_MAX (52)

#define VOICE_ACTION_TYPE_DEFAULT (0)
#define VOICE_ACTION_TYPE_COMBO   (1)
#define VOICE_ACTION_TYPE_MACRO   (2)
#define VOICE_ACTION_TYPE_MEDIA   (3)

/* 用户自定义语音模式 */
#define VOICE_MODE_MAX          (8)
#define VOICE_MODE_MASK_BYTES   (8)

typedef enum {
    KEY_DOWN = 0,
    KEY_UP,
    DELAY,
    MODIFY_DOWN,
    MODIFY_UP,
} macro_type_t;

typedef enum{
    kAutoClickTypeMouse = 0,
    kAutoClickTypeKeyboard,
} auto_click_type_e;

typedef struct {
    macro_type_t type;
    uint8_t operation;   //KEY_DOWN/UP = keycode锛汥ELAY = 10ms 鍗曚綅鍊硷紙0锝?55 鈫?0锝?550ms锛?
} macro_data_t;

void init_data_manager(void);
void dm_save_gaming_env(uint32_t env);
void dm_read_gaming_env(uint32_t *env);
void dm_save_standard_flag(uint8_t flag);
void dm_read_standard_flag(uint8_t *flag);
// void dm_save_working_env(uint32_t env);
// void dm_read_working_env(uint32_t *env);
void dm_save_combo_data(uint8_t index, uint8_t modifier, uint8_t keycode[6]);
void dm_save_macro_data(uint8_t index, uint8_t step_count, macro_data_t *macro_data);
void dm_save_auto_click_data(const uint8_t *data);
void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode);
void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data);
void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count, uint8_t *button, uint8_t *interval_10ms, uint16_t *coor_x, uint16_t *coor_y, uint8_t *scroll);
void dm_save_pc_password(uint8_t len, uint8_t password[]);
void dm_read_pc_password(uint8_t *len, uint8_t password[]);
void dm_save_display_mode(uint8_t mode);
uint8_t dm_read_display_mode(void);

/* 语音指令自定义动作：记录格式 [type][...]，type=0 表示默认。
 * 组合键：[1][modifier][key0..key5]（8 字节）
 * 宏：    [2][step_count][step_type][data]...（2 + 2*step_count 字节）
 */
bool dm_read_voice_action(uint8_t cmd_index, uint8_t *data, uint8_t max_len,
                          uint8_t *out_len);
void dm_save_voice_action(uint8_t cmd_index, const uint8_t *data, uint8_t len);

uint8_t dm_read_voice_mode_count(void);
void dm_save_voice_mode_count(uint8_t count);
bool dm_read_voice_mode(uint8_t index, uint8_t *trigger, uint8_t *mask);
void dm_save_voice_mode(uint8_t index, uint8_t trigger, const uint8_t *mask);

#endif
