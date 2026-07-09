#include "data_manager.h"
#include "ci_log.h"
#include "hid.h"
#include "analog_device.h"

void init_data_manager() {
    uint8_t default_mode = 0;
    uint8_t default_env[NV_WORKING_ENV_DATA_SIZE] = {0x00, 0x00, 0x00, 0x00};
    uint8_t auto_click_default_cfg[NV_AUTO_CLICK_DATA_SIZE] = {0x00, 0x01, 100, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t combo_default_cfg[NV_COMBO_DATA_SIZE] = {0};
    uint8_t macro_default_cfg[NV_MACRO_DATA_SIZE] = {0};
    uint32_t enter_sleep_time = EXIT_WAKEUP_TIME;
    uint8_t pc_password_default_cfg[NV_PC_PASSWORD_DATA_SIZE] = {0};
    cinv_item_init(NVDATA_ID_WORKING_MODE, sizeof(uint8_t), &default_mode);
    cinv_item_init(NVDATA_ID_WORKING_ENV, NV_WORKING_ENV_DATA_SIZE, default_env);
    cinv_item_init(NVDATA_ID_GAMING_ENV, NV_WORKING_ENV_DATA_SIZE, default_env);
    cinv_item_init(NVDATA_ID_PC_PASSWORD, NV_PC_PASSWORD_DATA_SIZE, pc_password_default_cfg);

    for (uint32_t i = NVDATA_ID_AUTO_CLICK_1; i <= NVDATA_ID_AUTO_CLICK_10; i++) {
        cinv_item_init(i, NV_AUTO_CLICK_DATA_SIZE, auto_click_default_cfg);
    }

    for (uint32_t i = NVDATA_ID_COMBO_1; i <= NVDATA_ID_COMBO_10; i++) {
        cinv_item_init(i, NV_COMBO_DATA_SIZE, combo_default_cfg);
    }

    for (uint32_t i = NVDATA_ID_MACRO_1; i <= NVDATA_ID_MACRO_10; i++) {
        cinv_item_init(i, NV_MACRO_DATA_SIZE, macro_default_cfg);
    }

    cinv_item_init(NVDATA_ID_ENTER_SLEEP_TIME, sizeof(enter_sleep_time), (uint8_t *)&enter_sleep_time);
}

void dm_save_mode(uint8_t mode) { 
    uint8_t data[1] = {mode};
    if (CINV_OPER_SUCCESS != cinv_item_write(NVDATA_ID_WORKING_MODE, sizeof(uint8_t), data)) {
        mprintf("write error\n");
    }
}

uint8_t dm_read_mode() { 
    uint16_t real_len = 0;
    uint8_t mode = 0;
    if (CINV_OPER_SUCCESS != cinv_item_read(NVDATA_ID_WORKING_MODE, sizeof(uint8_t), (uint8_t *)&mode, &real_len)) {
        mprintf("read error\n");
    }
    return mode;
}

void dm_save_env(uint32_t working_env, uint32_t gaming_env) {
    cinv_item_write(NVDATA_ID_WORKING_ENV, sizeof(uint32_t), (uint8_t *)&working_env);
    cinv_item_write(NVDATA_ID_GAMING_ENV, sizeof(uint32_t), (uint8_t *)&gaming_env);
}

void dm_read_env(uint32_t *working_env, uint32_t *gaming_env) { 
    uint16_t real_len = 0;
    cinv_item_read(NVDATA_ID_WORKING_ENV, sizeof(uint32_t), (uint8_t *)working_env, &real_len);
    cinv_item_read(NVDATA_ID_GAMING_ENV, sizeof(uint32_t), (uint8_t *)gaming_env, &real_len);
}

void dm_save_combo_data(uint8_t index, uint8_t modifier, const uint8_t keycode[6]) { 
    if (index >= NVDATA_COMBO_NUM) {
        mprintf("index error\n");
        return;
    }
    uint32_t id = NVDATA_ID_COMBO_1 + index;
    uint8_t data[NV_COMBO_DATA_SIZE] = {modifier, keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]};
    if (CINV_OPER_SUCCESS != cinv_item_write(id, NV_COMBO_DATA_SIZE, data)) {
        mprintf("write error\n");
    }
}

void dm_save_macro_data(uint8_t index, uint8_t step_count, const macro_data_t *macro_data) {
    if (index >= NVDATA_MACRO_NUM) {
        mprintf("index error\n");
        return;
    }
    if (step_count > MAX_MACRO_STEP) {
        mprintf("step_count error\n");
        return;
    }
    uint32_t id = NVDATA_ID_MACRO_1 + index;
    uint8_t data[NV_MACRO_DATA_SIZE] = {0};
    data[0] = step_count;
    for (uint8_t i = 0; i < step_count; i++) {
        data[i * 2 + 1] = macro_data[i].type;
        data[i * 2 + 2] = macro_data[i].operation;
    }
    if (CINV_OPER_SUCCESS != cinv_item_write(id, NV_MACRO_DATA_SIZE, data)) {
        mprintf("write error\n");
    }
}

void dm_save_auto_click_data(const uint8_t* data) { 
    uint8_t index = data[0];
    if (index >= NVDATA_AUTO_CLICK_NUM) {
        mprintf("index error\n");
        return;
    }
    uint8_t save_data[NV_AUTO_CLICK_DATA_SIZE] = {0};
    uint32_t id = NVDATA_ID_AUTO_CLICK_1 + index;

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
        mprintf("type: %d, click_count: %d, click_interval: %d, button: %d, coor_x: %d, coor_y: %d, scroll: %d\n", type, click_count, click_interval_10ms, button, coor_x, coor_y, scroll);
        if (CINV_OPER_SUCCESS != cinv_item_write(id, NV_AUTO_CLICK_DATA_SIZE, save_data)) {
            mprintf("write error\n");
        }
    } else if (type == kAutoClickTypeKeyboard) { 
        uint8_t count = data[2];
        uint8_t interval_10ms = data[3];
        uint8_t button = data[4];
        save_data[0] = type;
        save_data[1] = count;
        save_data[2] = interval_10ms;
        save_data[3] = button;
        mprintf("type: %d, count: %d, button: %d, interval: %d\n", type, count, button, interval_10ms);
        if (CINV_OPER_SUCCESS != cinv_item_write(id, NV_AUTO_CLICK_DATA_SIZE, save_data)) {
            mprintf("write error\n");
        }
    }
}

void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode) { 
    uint16_t real_len = 0;
    uint8_t data[NV_COMBO_DATA_SIZE] = {0};
    if (index >= NVDATA_COMBO_NUM) {
        mprintf("index error\n");
        return;
    }
    uint32_t id = NVDATA_ID_COMBO_1 + index;
    if (CINV_OPER_SUCCESS != cinv_item_read(id, NV_COMBO_DATA_SIZE, data, &real_len)) {
        mprintf("read error\n");
        return;
    }
    *modifier = data[0];
    for (int i = 0; i < 6; i++) {
        keycode[i] = data[i + 1];
    }
    mprintf("modifier: %d, keycode: %d %d %d %d %d %d\n", *modifier, keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]);
}

void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data) { 
    uint16_t real_len = 0;
    uint8_t data[NV_MACRO_DATA_SIZE];
    if (index >= NVDATA_MACRO_NUM) {
        mprintf("index error\n");
        return;
    }
    uint32_t id = NVDATA_ID_MACRO_1 + index;
    if (CINV_OPER_SUCCESS != cinv_item_read(id, NV_MACRO_DATA_SIZE, data, &real_len)) {
        mprintf("read error\n");
        return;
    }
    for (int i = 0; i < NV_MACRO_DATA_SIZE; i++) {
        mprintf("data[%d]: %d\n", i, data[i]);
    }
    *step_count = data[0];
    for (int i = 0; i < *step_count; i++) { 
        macro_data[i].type = data[i * 2 + 1];
        macro_data[i].operation = data[i * 2 + 2];
    }
}

void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count, uint8_t *button, uint8_t *interval_10ms, uint16_t *coor_x, uint16_t *coor_y, uint8_t *scroll) { 
    uint16_t real_len = 0;
    uint8_t data[NV_AUTO_CLICK_DATA_SIZE] = {0};
    
    if (index >= NVDATA_AUTO_CLICK_NUM) {
        mprintf("index error\n");
        return;
    }
    
    uint32_t id = NVDATA_ID_AUTO_CLICK_1 + index;
    
    if (CINV_OPER_SUCCESS != cinv_item_read(id, NV_AUTO_CLICK_DATA_SIZE, data, &real_len)) {
        mprintf("read error\n");
        return;
    }

    if (real_len < 4) {
        mprintf("data len error: %d\n", real_len);
        return;
    }

    *type = data[0];

    if (*type == kAutoClickTypeMouse) {
        if (real_len < 9) {
            mprintf("Mouse data incomplete: len=%d\n", real_len);
            return;
        }

        *count = data[1];
        *interval_10ms = data[2];
        *button = data[3];
        *coor_x = data[4] | (data[5] << 8);
        *coor_y = data[6] | (data[7] << 8);
        *scroll = data[8];

        mprintf("Read AutoClick[%d]: Type=Mouse, Count=%d, Interval=%d, Button=%d, X=%d, Y=%d, Scroll=%d\n", 
                index, *count, *interval_10ms, *button, *coor_x, *coor_y, *scroll);

    } else if (*type == kAutoClickTypeKeyboard) {
        *count = data[1];
        *interval_10ms = data[2];
        *button = data[3];
        
        
        if (coor_x) *coor_x = 0;
        if (coor_y) *coor_y = 0;
        if (scroll) *scroll = 0;
        
        mprintf("Read AutoClick[%d]: Type=Keyboard, Count=%d, Key=%d, Interval=%d\n", 
                index, *count, *button, *interval_10ms);
    } else {
        mprintf("Read AutoClick[%d]: Unknown Type %d\n", index, *type);
    }
}

void dm_save_enter_sleep_time(uint32_t time_ms) {
    cinv_item_write(NVDATA_ID_ENTER_SLEEP_TIME, sizeof(time_ms), (uint8_t *)&time_ms);
}

uint32_t dm_read_enter_sleep_time() { 
    uint16_t real_len = 0;
    uint32_t time_ms = 0;
    if (CINV_OPER_SUCCESS != cinv_item_read(NVDATA_ID_ENTER_SLEEP_TIME, sizeof(time_ms), (uint8_t *)&time_ms, &real_len)) {
        mprintf("read error\n");
        return EXIT_WAKEUP_TIME;
    }
    if (time_ms < 1000) {
        time_ms = 1000;
    }
    return time_ms;
}

void dm_save_pc_password(const char *password, uint8_t len) { 
    if (len > NV_PC_PASSWORD_DATA_SIZE - 1) {
        mprintf("password too long\n");
        return;
    }
    uint8_t data[NV_PC_PASSWORD_DATA_SIZE] = {0};
    data[0] = len;
    memcpy(data + 1, password, len);

    if (CINV_OPER_SUCCESS != cinv_item_write(NVDATA_ID_PC_PASSWORD, NV_PC_PASSWORD_DATA_SIZE, data)) {
        mprintf("write error\n");
    }
}

void dm_read_pc_password(char *password, uint8_t *len) { 
    uint16_t real_len = 0;
    uint8_t data[NV_PC_PASSWORD_DATA_SIZE] = {0};
    if (CINV_OPER_SUCCESS != cinv_item_read(NVDATA_ID_PC_PASSWORD, NV_PC_PASSWORD_DATA_SIZE, data, &real_len)) {
        mprintf("read error\n");
    }
    *len = data[0];
    memcpy(password, data + 1, *len);\
}