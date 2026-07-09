#ifndef _DATA_MANAGER_H_
#define _DATA_MANAGER_H_ 

#include "stdio.h"
#include "user_flash.h"
#include "hid.h"

#define NVDATA_AUTO_CLICK_NUM       (10)
#define NVDATA_MACRO_NUM            (10)    
#define NVDATA_COMBO_NUM            (10)

#define MAX_MACRO_STEP  (25)

typedef enum {
    KEY_DOWN = 0,
    KEY_UP,
    DELAY,
    MODIFY_DOWN,
    MODIFY_UP,
} macro_type_t;

typedef struct {
    macro_type_t type;
    uint8_t operation;   //KEY_DOWN/UP = keycode锛汥ELAY = 10ms 鍗曚綅鍊硷紙0锝?55 鈫?0锝?550ms锛?
} macro_data_t;

void init_data_manager(void);
void dm_save_gaming_env(uint32_t env);
void dm_read_gaming_env(uint32_t *env);
// void dm_save_working_env(uint32_t env);
// void dm_read_working_env(uint32_t *env);
// void dm_save_combo_data(uint8_t index, uint8_t modifier, uint8_t keycode[6]);
// void dm_save_macro_data(uint8_t index, uint8_t step_count, macro_data_t *macro_data);
// void dm_save_auto_click_data(uint8_t index, uint8_t type, uint8_t count, uint8_t button, uint8_t interval_10ms);
// void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode);
// void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data);
// void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count, uint8_t *button, uint8_t *interval_10ms);

#endif
