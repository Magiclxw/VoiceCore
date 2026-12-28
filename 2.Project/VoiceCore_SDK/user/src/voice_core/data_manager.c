#include "data_manager.h"
#include "uni_log.h"
#include "string.h"

#define TAG "data_mgr"

static const char *key_gaming_env = "voice_core_gaming_env";


void init_data_manager(void) {
    if (0 != user_flash_init()) {
    LOGE(TAG, "user_flash_init failed.");
    return;
  }

    // uint32_t default_env = 0;
    // int save_len = 0;
    // int ret = user_flash_get_env_blob(key_gaming_env, &default_env, sizeof(default_env), &save_len);
    // if (ret < 0 || save_len == 0) {
    //     user_flash_set_env_blob(key_gaming_env, &default_env, sizeof(default_env));
    // }
}

void dm_save_gaming_env(uint32_t env) {
    user_flash_set_env_blob(FLASH_ENV_WORKING_ENV, &env, sizeof(env));
}

void dm_read_gaming_env(uint32_t *env) {
    int save_len = 0;
    user_flash_get_env_blob(FLASH_ENV_WORKING_ENV, env, sizeof(uint32_t), &save_len);
    if (save_len == 0) {
        *env = 0;
    }
}

void dm_save_standard_flag(uint8_t flag) {
    user_flash_set_env_blob(FLASH_ENV_KEY_STANDARD_FLAG, &flag, sizeof(flag));
}

void dm_read_standard_flag(uint8_t *flag) {
    int save_len = 0;
    user_flash_get_env_blob(FLASH_ENV_KEY_STANDARD_FLAG, flag, sizeof(uint32_t), &save_len);
    if (save_len == 0) {
        *flag = 0;
    }
}

// void dm_save_working_env(uint32_t env) {
//     user_flash_set_env_blob(key_gaming_env, &env, sizeof(env));
// }

// void dm_read_working_env(uint32_t *env) {
//     int save_len = 0;
//     user_flash_get_env_blob(key_gaming_env, env, sizeof(uint32_t), &save_len);
//     if (save_len == 0) {
//         *env = 0;
//     }
// }

void dm_save_combo_data(uint8_t index, uint8_t modifier, uint8_t keycode[6]) {
    if (index > NVDATA_COMBO_NUM) {
        LOGE(TAG, "combo index error: %d", index);
        return;
    }
    
    uint8_t data[7] = {modifier, keycode[0], keycode[1], keycode[2],
                       keycode[3], keycode[4], keycode[5]};
    user_flash_set_env_blob(FLASH_ENV_KEY_COMBO, data, 7);
}

void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode) {
    int save_len = 0;
    uint8_t data[7];
    if (index > NVDATA_COMBO_NUM) {
        LOGE(TAG, "combo index error: %d", index);
        return;
    }

    if (0 > user_flash_get_env_blob(FLASH_ENV_KEY_COMBO, data, 7, &save_len) || save_len == 0) {
        LOGE(TAG, "combo read error: index=%d", index);
        return;
    }
    *modifier = data[0];
    int i;
    for (i = 0; i < 6; i++) {
        keycode[i] = data[i + 1];
    }
    LOGT(TAG, "combo: index=%d, modifier=%d", index, *modifier);
}

void dm_save_macro_data(uint8_t index, uint8_t step_count, macro_data_t *macro_data) {
    if (index > NVDATA_MACRO_NUM) {
        LOGE(TAG, "macro index error: %d", index);
        return;
    }
    if (step_count > MAX_MACRO_STEP) {
        LOGE(TAG, "macro step_count error: %d", step_count);
        return;
    }
    uint8_t data[64] = {0};
    data[1] = step_count;
    uint8_t i;
    for (i = 0; i < step_count; i++) {
        data[i * 2 + 2] = macro_data[i].type;
        data[i * 2 + 3] = macro_data[i].operation;
    }
    user_flash_set_env_blob(FLASH_ENV_KEY_MACRO, data, 64);
}

void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data) {
    int save_len = 0;
    uint8_t data[64];
    if (index > NVDATA_MACRO_NUM) {
        LOGE(TAG, "macro index error: %d", index);
        return;
    }
    
    if (0 > user_flash_get_env_blob(FLASH_ENV_KEY_MACRO, data, 64, &save_len) || save_len == 0) {
        LOGE(TAG, "macro read error: index=%d", index);
        return;
    }
    *step_count = data[1];
    int i;
    for (i = 0; i < *step_count; i++) {
        macro_data[i].type = data[i * 2 + 2];
        macro_data[i].operation = data[i * 2 + 3];
    }
}

void dm_save_auto_click_data(const uint8_t *data) {
    uint8_t save_data[9] = {0};

    auto_click_type_e type = data[1];

    if (type == kAutoClickTypeMouse) {
        uint8_t click_count = data[2];
        uint8_t click_interval_10ms = data[3];
        uint8_t button = data[4];
        uint16_t coor_x = data[5] | (data[6] << 8);
        uint16_t coor_y = data[7] | (data[8] << 8);
        uint8_t scroll = data[9];
        save_data[0] = type;
        save_data[1] = click_count;
        save_data[2] = click_interval_10ms;
        save_data[3] = button;
        save_data[4] = coor_x;
        save_data[5] = coor_x >> 8;
        save_data[6] = coor_y;
        save_data[7] = coor_y >> 8;
        save_data[8] = scroll;
        
        user_flash_set_env_blob(FLASH_ENV_KEY_AUTOCLICK, save_data, 9);
    } else if (type == kAutoClickTypeKeyboard) { 
        uint8_t count = data[2];
        uint8_t interval_10ms = data[3];
        uint8_t button = data[4];
        save_data[0] = type;
        save_data[1] = count;
        save_data[2] = interval_10ms;
        save_data[3] = button;

        user_flash_set_env_blob(FLASH_ENV_KEY_AUTOCLICK, save_data, 9);
    }
}

void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count, uint8_t *button, uint8_t *interval_10ms, uint16_t *coor_x, uint16_t *coor_y, uint8_t *scroll) {
    uint16_t real_len = 0;
    uint8_t data[9] = {0};

    user_flash_get_env_blob(FLASH_ENV_KEY_AUTOCLICK, data, 9, &real_len);

    *type = data[0];

    if (*type == kAutoClickTypeMouse) {
        if (real_len < 9) {
            return;
        }

        *count = data[1];
        *interval_10ms = data[2];
        *button = data[3];
        *coor_x = data[4] | (data[5] << 8);
        *coor_y = data[6] | (data[7] << 8);
        *scroll = data[8];

    } else if (*type == kAutoClickTypeKeyboard) {
        *count = data[1];
        *interval_10ms = data[2];
        *button = data[3];
        
        
        if (coor_x) *coor_x = 0;
        if (coor_y) *coor_y = 0;
        if (scroll) *scroll = 0;
    }
}

void dm_save_display_mode(uint8_t mode) {
    mode = (mode == 0) ? 0 : 1;  /* 0 = emote, 1 = clock */
    user_flash_set_env_blob(FLASH_ENV_KEY_DISPLAY_MODE, &mode, sizeof(mode));
}

uint8_t dm_read_display_mode(void) {
    uint8_t mode = 0;
    int save_len = 0;
    if (user_flash_get_env_blob(FLASH_ENV_KEY_DISPLAY_MODE, &mode,
                                sizeof(mode), &save_len) < 0 ||
        save_len == 0) {
        return 0;
    }
    return (mode == 1) ? 1 : 0;
}

void dm_save_pc_password(uint8_t len, uint8_t password[]) {
    user_flash_set_env_blob(FLASH_ENV_KEY_PASSWORD, password, len);
}

void dm_read_pc_password(uint8_t *len, uint8_t password[]) {
    int save_len = 0;
    user_flash_get_env_blob(FLASH_ENV_KEY_PASSWORD, password, 40, &save_len);
    *len = save_len;
    if (save_len == 0) {
        *password = 0;
    }
}

static void dm_voice_action_key(uint8_t index, char key[6]) {
    static const char hex[] = "0123456789ABCDEF";
    key[0] = 'V';
    key[1] = 'A';
    key[2] = '_';
    key[3] = hex[(index >> 4) & 0x0F];
    key[4] = hex[index & 0x0F];
    key[5] = '\0';
}

bool dm_read_voice_action(uint8_t cmd_index, uint8_t *data, uint8_t max_len,
                          uint8_t *out_len) {
    char key[6];
    int save_len = 0;

    if (data == NULL || max_len == 0 || out_len == NULL ||
        cmd_index >= VOICE_ACTION_SLOT_MAX) {
        return false;
    }
    *out_len = 0;
    dm_voice_action_key(cmd_index, key);

    if (0 > user_flash_get_env_blob(key, data, max_len, &save_len) ||
        save_len <= 0) {
        return false;
    }
    if (save_len > max_len) {
        save_len = max_len;
    }
    *out_len = (uint8_t)save_len;
    return true;
}

void dm_save_voice_action(uint8_t cmd_index, const uint8_t *data, uint8_t len) {
    char key[6];

    if (cmd_index >= VOICE_ACTION_SLOT_MAX || data == NULL ||
        len == 0 || len > VOICE_ACTION_RECORD_MAX) {
        return;
    }
    dm_voice_action_key(cmd_index, key);
    user_flash_set_env_blob(key, data, len);
}

static void dm_voice_mode_key(uint8_t index, char key[6]) {
    static const char hex[] = "0123456789ABCDEF";
    key[0] = 'V';
    key[1] = 'M';
    key[2] = '_';
    key[3] = hex[(index >> 4) & 0x0F];
    key[4] = hex[index & 0x0F];
    key[5] = '\0';
}

uint8_t dm_read_voice_mode_count(void) {
    uint8_t count = 0;
    int save_len = 0;
    if (0 > user_flash_get_env_blob("VM_CNT", &count, sizeof(count), &save_len) ||
        save_len <= 0) {
        return 0;
    }
    return count;
}

void dm_save_voice_mode_count(uint8_t count) {
    user_flash_set_env_blob("VM_CNT", &count, sizeof(count));
}

bool dm_read_voice_mode(uint8_t index, uint8_t *trigger, uint8_t *mask) {
    char key[6];
    uint8_t data[1 + VOICE_MODE_MASK_BYTES];
    int save_len = 0;

    if (index >= VOICE_MODE_MAX || trigger == NULL || mask == NULL) {
        return false;
    }
    dm_voice_mode_key(index, key);
    if (0 > user_flash_get_env_blob(key, data, sizeof(data), &save_len) ||
        save_len < (int)sizeof(data)) {
        return false;
    }
    *trigger = data[0];
    memcpy(mask, &data[1], VOICE_MODE_MASK_BYTES);
    return true;
}

void dm_save_voice_mode(uint8_t index, uint8_t trigger, const uint8_t *mask) {
    char key[6];
    uint8_t data[1 + VOICE_MODE_MASK_BYTES];

    if (index >= VOICE_MODE_MAX || mask == NULL) {
        return;
    }
    dm_voice_mode_key(index, key);
    data[0] = trigger;
    memcpy(&data[1], mask, VOICE_MODE_MASK_BYTES);
    user_flash_set_env_blob(key, data, sizeof(data));
}