#ifndef VOICE_CORE_H__
#define VOICE_CORE_H__

#include "FreeRTOS.h"
#include "user_ch9329.h"
#include "string.h"

#define VOICE_CORE_NORMAL   (0)

#define VOICE_CORE_TYPE (VOICE_CORE_NORMAL)
#define VOICE_CORE_VERSION_1 (0)
#define VOICE_CORE_VERSION_2 (0)
#define VOICE_CORE_VERSION_3 (0)
#define VOICE_CORE_VERSION_4 (1)


#define WORKING_ENV_NONE            (0)
#define WORKING_ENV_GLOBAL          (TU_BIT(0))
#define WORKING_ENV_LC_EDA          (TU_BIT(1))
#define WORKING_ENV_PPT             (TU_BIT(2))
#define WORKING_ENV_WORD            (TU_BIT(3))
#define WORKING_ENV_EXCEL           (TU_BIT(4))
#define WORKING_ENV_VSCODE          (TU_BIT(5))
#define WORKING_ENV_PS              (TU_BIT(6))
#define WORKING_ENV_SOLIDWORKS      (TU_BIT(7))
#define WORKING_ENV_EDGE            (TU_BIT(8))
#define WORKING_ENV_KB_MS           (TU_BIT(9))

#define GAMING_ENV_NONE             (0)
#define GAMING_ENV_DELTA_FORCE      (TU_BIT(0))
#define GAMING_ENV_PUBG             (TU_BIT(1))
#define GAMING_ENV_OW               (TU_BIT(2))
#define GAMING_ENV_AREAN_BREAKOUT   (TU_BIT(3))


typedef enum WorkModeEnum {
    kWorkingModeOffice = 0,
    kWorkingModeGaming,     //游戏模式
    kWorkingModeSetting,    //设置模式
    kWorkingModeKeepAwake,   //防止休眠模式
    kWorkingModeAutoClick,   //自动点击模式
    kWorkingModeMacro,      // 宏模式
}WorkMode_e;

int voice_core_init(void);
bool update_mode(uint16_t id);
void on_sys_power_on();
void on_sys_weakup();
void on_sys_sleep();
void on_sys_active();
void on_sys_error();
uint32_t get_working_env();
uint8_t get_working_mode();
void set_working_mode(uint8_t mode);

#endif