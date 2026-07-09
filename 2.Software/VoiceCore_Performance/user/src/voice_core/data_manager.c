#include "data_manager.h"
#include "uni_log.h"

#define TAG "data_mgr"

static const char *key_gaming_env = "voice_core_gaming_env";


void init_data_manager(void) {
    if (0 != user_flash_init()) {
    LOGE(TAG, "user_flash_init failed.");
    return -1;
  }

    uint32_t default_env = 0;
    int save_len = 0;
    int ret = user_flash_get_env_blob(key_gaming_env, &default_env, sizeof(default_env), &save_len);
    if (ret < 0 || save_len == 0) {
        user_flash_set_env_blob(key_gaming_env, &default_env, sizeof(default_env));
    }
}

void dm_save_gaming_env(uint32_t env) {
    user_flash_set_env_blob(key_gaming_env, &env, sizeof(env));
}

void dm_read_gaming_env(uint32_t *env) {
    int save_len = 0;
    user_flash_get_env_blob(key_gaming_env, env, sizeof(uint32_t), &save_len);
    if (save_len == 0) {
        *env = 0;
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

// void dm_save_combo_data(uint8_t index, uint8_t modifier, uint8_t keycode[6]) {
//     if (index >= NVDATA_COMBO_NUM) {
//         LOGE(TAG, "combo index error: %d", index);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_combo_fmt, index);
//     uint8_t data[7] = {modifier, keycode[0], keycode[1], keycode[2],
//                        keycode[3], keycode[4], keycode[5]};
//     user_flash_set_env_blob(key, data, 7);
// }

// void dm_save_macro_data(uint8_t index, uint8_t step_count, macro_data_t *macro_data) {
//     if (index >= NVDATA_MACRO_NUM) {
//         LOGE(TAG, "macro index error: %d", index);
//         return;
//     }
//     if (step_count > MAX_MACRO_STEP) {
//         LOGE(TAG, "macro step_count error: %d", step_count);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_macro_fmt, index);
//     uint8_t data[64] = {0};
//     data[1] = step_count;
//     uint8_t i;
//     for (i = 0; i < step_count; i++) {
//         data[i * 2 + 2] = macro_data[i].type;
//         data[i * 2 + 3] = macro_data[i].operation;
//     }
//     user_flash_set_env_blob(key, data, 64);
// }

// void dm_save_auto_click_data(uint8_t index, uint8_t type, uint8_t count,
//                              uint8_t button, uint8_t interval_10ms) {
//     if (index >= NVDATA_AUTO_CLICK_NUM) {
//         LOGE(TAG, "auto_click index error: %d", index);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_auto_click_fmt, index);
//     uint8_t data[4] = {type, count, button, interval_10ms};
//     user_flash_set_env_blob(key, data, 4);
// }

// void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode) {
//     int save_len = 0;
//     uint8_t data[7];
//     if (index >= NVDATA_COMBO_NUM) {
//         LOGE(TAG, "combo index error: %d", index);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_combo_fmt, index);
//     if (0 > user_flash_get_env_blob(key, data, 7, &save_len) || save_len == 0) {
//         LOGE(TAG, "combo read error: index=%d", index);
//         return;
//     }
//     *modifier = data[0];
//     int i;
//     for (i = 0; i < 6; i++) {
//         keycode[i] = data[i + 1];
//     }
//     LOGT(TAG, "combo: index=%d, modifier=%d", index, *modifier);
// }

// void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data) {
//     int save_len = 0;
//     uint8_t data[64];
//     if (index >= NVDATA_MACRO_NUM) {
//         LOGE(TAG, "macro index error: %d", index);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_macro_fmt, index);
//     if (0 > user_flash_get_env_blob(key, data, 64, &save_len) || save_len == 0) {
//         LOGE(TAG, "macro read error: index=%d", index);
//         return;
//     }
//     *step_count = data[1];
//     int i;
//     for (i = 0; i < *step_count; i++) {
//         macro_data[i].type = data[i * 2 + 2];
//         macro_data[i].operation = data[i * 2 + 3];
//     }
// }

// void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count,
//                              uint8_t *button, uint8_t *interval_10ms) {
//     int save_len = 0;
//     uint8_t data[4];
//     if (index >= NVDATA_AUTO_CLICK_NUM) {
//         LOGE(TAG, "auto_click index error: %d", index);
//         return;
//     }
//     char key[32];
//     snprintf(key, sizeof(key), key_auto_click_fmt, index);
//     if (0 > user_flash_get_env_blob(key, data, 4, &save_len) || save_len == 0) {
//         LOGE(TAG, "auto_click read error: index=%d", index);
//         return;
//     }
//     *type = data[0];
//     *count = data[1];
//     *button = data[2];
//     *interval_10ms = data[3];
// }
