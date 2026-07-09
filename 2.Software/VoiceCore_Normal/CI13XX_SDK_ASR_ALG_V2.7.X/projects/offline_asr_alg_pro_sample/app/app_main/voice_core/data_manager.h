#ifndef _DATA_MANAGER_H_
#define _DATA_MANAGER_H_ 

#include "stdio.h"
#include "ci_nvdata_manage.h"

#define NVDATA_AUTO_CLICK_NUM       (10)
#define NVDATA_MACRO_NUM            (10)    
#define NVDATA_COMBO_NUM            (10)

#define MAX_MACRO_STEP  (25)

#define NVDATA_ID_WORKING_ENV       (0x00000010)
#define NVDATA_ID_GAMING_ENV        (0x00000011)
#define NVDATA_ID_WORKING_MODE      (0x00000012)
#define NVDATA_ID_PC_PASSWORD       (0x00000013)
#define NVDATA_ID_AUTO_CLICK_1      (0x00000101)
#define NVDATA_ID_AUTO_CLICK_2      (0x00000102)
#define NVDATA_ID_AUTO_CLICK_3      (0x00000103)
#define NVDATA_ID_AUTO_CLICK_4      (0x00000104)
#define NVDATA_ID_AUTO_CLICK_5      (0x00000105)
#define NVDATA_ID_AUTO_CLICK_6      (0x00000106)
#define NVDATA_ID_AUTO_CLICK_7      (0x00000107)
#define NVDATA_ID_AUTO_CLICK_8      (0x00000108)
#define NVDATA_ID_AUTO_CLICK_9      (0x00000109)
#define NVDATA_ID_AUTO_CLICK_10     (0x0000010A)
#define NVDATA_ID_MACRO_1           (0x00000200)
#define NVDATA_ID_MACRO_2           (0x00000201)
#define NVDATA_ID_MACRO_3           (0x00000202)
#define NVDATA_ID_MACRO_4           (0x00000203)
#define NVDATA_ID_MACRO_5           (0x00000204)
#define NVDATA_ID_MACRO_6           (0x00000205)
#define NVDATA_ID_MACRO_7           (0x00000206)
#define NVDATA_ID_MACRO_8           (0x00000207)
#define NVDATA_ID_MACRO_9           (0x00000208)
#define NVDATA_ID_MACRO_10          (0x00000209)
#define NVDATA_ID_COMBO_1           (0x00000300)
#define NVDATA_ID_COMBO_2           (0x00000301)
#define NVDATA_ID_COMBO_3           (0x00000302)
#define NVDATA_ID_COMBO_4           (0x00000303)
#define NVDATA_ID_COMBO_5           (0x00000304)
#define NVDATA_ID_COMBO_6           (0x00000305)
#define NVDATA_ID_COMBO_7           (0x00000306)
#define NVDATA_ID_COMBO_8           (0x00000307)
#define NVDATA_ID_COMBO_9           (0x00000308)
#define NVDATA_ID_COMBO_10          (0x00000309)
#define NVDATA_ID_ENTER_SLEEP_TIME  (0x00000400)


#define NV_WORKING_MODE_DATA_SIZE       (1)
#define NV_WORKING_ENV_DATA_SIZE        (4)
#define NV_AUTO_CLICK_DATA_SIZE         (9)
#define NV_COMBO_DATA_SIZE              (7)
#define NV_MACRO_DATA_SIZE              (64)
#define NV_ENTER_SLEEP_TIME_DATA_SIZE   (4)
#define NV_PC_PASSWORD_DATA_SIZE        (30)
// typedef enum {
//     kAutoClickTypeMouse = 0,
//     kAutoClickTypeKeyboard,
// } auto_click_type_e;

typedef enum {
    KEY_DOWN = 0,
    KEY_UP,
    DELAY,
    MODIFY_DOWN,
    MODIFY_UP,
} macro_type_t;

typedef struct {
    macro_type_t type;
    uint8_t operation;   //KEY_DOWN/UP = keycode；DELAY = 10ms 单位值（0～255 → 0～2550ms）
} macro_data_t;

void init_data_manager(void);
void dm_save_mode(uint8_t mode);
uint8_t dm_read_mode();
void dm_save_env(uint32_t working_env, uint32_t gaming_env);
void dm_read_env(uint32_t *working_env, uint32_t *gaming_env);
void dm_save_combo_data(uint8_t index, uint8_t modifier, const uint8_t keycode[6]);
void dm_read_combo_data(uint8_t index, uint8_t *modifier, uint8_t *keycode);
void dm_save_macro_data(uint8_t index, uint8_t step_count,const macro_data_t *macro_data);
void dm_read_macro_data(uint8_t index, uint8_t *step_count, macro_data_t *macro_data);
void dm_save_auto_click_data(const uint8_t* data);
void dm_read_auto_click_data(uint8_t index, uint8_t *type, uint8_t *count, uint8_t *button, uint8_t *interval_10ms, uint16_t *coor_x, uint16_t *coor_y, uint8_t *scroll);
void dm_save_enter_sleep_time(uint32_t time_ms);
uint32_t dm_read_enter_sleep_time();
void dm_save_pc_password(const char *password, uint8_t len);
void dm_read_pc_password(char *password, uint8_t *len);
#endif