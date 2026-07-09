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

#define GAMING_ENV_NONE             (0)
#define GAMING_ENV_DELTA_FORCE      (TU_BIT(0))
#define GAMING_ENV_PUBG             (TU_BIT(1))
#define GAMING_ENV_OVERWATCH        (TU_BIT(2))
#define GAMING_ENV_ARENA_BREAKOUT   (TU_BIT(3))

typedef enum WorkModeEnum {
    kWorkingModeNormal = 0,
    kWorkingModeSetting,    //璁剧疆妯″紡
    kWorkingModeKeepAwake,   //闃叉浼戠湢妯″紡
    kWorkingModeAutoClick,   //鑷姩鐐瑰嚮妯″紡
    kWorkingModeMacro,      // 瀹忔ā寮?
}WorkMode_e;

int voice_core_init(void);
void on_sys_power_on(void);
void on_sys_weakup(void);
void on_sys_sleep(void);
void on_sys_active(void);
void on_sys_error(void);

#endif
