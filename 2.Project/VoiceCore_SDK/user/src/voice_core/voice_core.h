#ifndef VOICE_CORE_H__
#define VOICE_CORE_H__

#include "FreeRTOS.h"
#include <stdbool.h>
#include <stdint.h>
#include "user_ch9329.h"

#define VOICE_CORE_GAMING    (1)

#define VOICE_CORE_TYPE (VOICE_CORE_GAMING)
#define VOICE_CORE_VERSION_1 (0)
#define VOICE_CORE_VERSION_2 (0)
#define VOICE_CORE_VERSION_3 (0)
#define VOICE_CORE_VERSION_4 (1)


typedef struct {
    char cmd[16];
    char word_str[64];
} custom_setting_data_t;

typedef enum {
    WORKING_MODE_NONE = 0,
    WORKING_MODE_AUTO_CLICK,
    WORKING_MODE_KEEP_AWAKE,
}working_mode_enum;

typedef enum  {
    WORKING_ENV_NONE = 0,
    WORKING_ENV_STANDARD,
    WORKING_ENV_DELTA_FORCE,
    WORKING_ENV_PUBG,
    WORKING_ENV_OVERWATCH,
    WORKING_ENV_ARENA_BREAKOUT,
    WORKING_ENV_GTA5,
    WORKING_ENV_KEYBOARD_MOUSE,
    WORKING_ENV_CELLPHONE,
    WORKING_ENV_PR,
    WORKING_ENV_PPT,
    WORKING_ENV_EXCEL,
    WORKING_ENV_WORD,
}working_env_enum;




int voice_core_init(void);
void on_sys_power_on(void);
void on_sys_weakup(void);
void on_sys_sleep(void);
void on_sys_active(void);
void on_sys_error(void);

#endif
