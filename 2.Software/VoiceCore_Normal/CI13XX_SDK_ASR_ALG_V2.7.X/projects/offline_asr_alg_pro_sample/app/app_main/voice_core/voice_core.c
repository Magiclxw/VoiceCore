#include "voice_core.h"
#include "user_ch9329.h"
#include "user_led.h"
#include "data_manager.h"
#include "analog_device.h"
#include "task.h"
#include "timers.h"
#include "hid_protocol.h"
#include "ci_log.h"
#include "ci130x_dpmu.h"

#define TAG "VOICE_CORE"

extern void set_state_enter_wakeup(uint32_t exit_wakup_ms);      /* 设置退出唤醒时间 */

uint32_t current_working_environment = WORKING_ENV_NONE;
uint32_t current_gaming_environment = GAMING_ENV_NONE;
static WorkMode_e s_current_mode = kWorkingModeOffice;
static uint32_t s_enter_wakeup_time = EXIT_WAKEUP_TIME;

TaskHandle_t voice_core_task_handle = NULL;
static void voice_core_task(void *pvParameters);
static void notify_current_mode();
static void handle_parsed_cmd(const parsed_cmd_t *cmd);
static bool update_gaming_env(uint16_t id);
static bool update_working_env(uint16_t id);
static bool try_switch_gaming_env(uint16_t id);
static bool try_switch_working_env(uint16_t id);
static bool execute_gaming_command(uint16_t id);
static bool execute_working_command(uint16_t id);

static void set_working_env(uint32_t working_env);
static void set_gaming_env(uint32_t gaming_env);

int voice_core_init(void) {
  init_led();
  init_device();
  vTaskDelay(pdMS_TO_TICKS(500));
  init_ch9329();
  init_data_manager();
  init_hid_protocol();

  dm_read_env(&current_working_environment, &current_gaming_environment);
  s_enter_wakeup_time = dm_read_enter_sleep_time();
  s_current_mode = dm_read_mode();

  mprintf("current_working_environment: %x, enter_wakeup_time: %d\n", current_working_environment, s_enter_wakeup_time);

  xTaskCreate(voice_core_task, "voice_core_task", 1024, NULL, 5, &voice_core_task_handle);
  return 0;
}

static void voice_core_task(void *pvParameters) { 
  parsed_cmd_t cmd;
  while(1){
    if (xQueueReceive(xCmdQueue, &cmd, portMAX_DELAY)) {
      handle_parsed_cmd(&cmd);
    }
  }
}

static void handle_parsed_cmd(const parsed_cmd_t *cmd) {
    switch (cmd->cmd_type) {
      case CMD_TYPE_GET_VERSION: {
        uint8_t data[5] = {VOICE_CORE_TYPE, VOICE_CORE_VERSION_1, VOICE_CORE_VERSION_2, VOICE_CORE_VERSION_3, VOICE_CORE_VERSION_4};
        send_frame(CMD_TYPE_VERSION_DATA, data, 5);
        break;
      }
      case CMD_TYPE_GET_STATUS: {
          notify_current_mode();
          break;
      }
      case CMD_TYPE_SET_MODE: {
          uint8_t working_mode = cmd->params.set_mode.working_mode;

          exec_stop_keep_awake();

          if (working_mode == kWorkingModeOffice) {
            set_working_mode(working_mode);
            set_working_env(cmd->params.set_mode.enveriment);
            mprintf("working_mode: %d, working_env: %x", working_mode, cmd->params.set_mode.enveriment);
            // 发送响应
            notify_current_mode();
          } else if (working_mode == kWorkingModeKeepAwake) {
            mprintf("keep awake");
            exec_start_keep_awake();
          } else if (working_mode == kWorkingModeSetting) {
            mprintf("setting");
          } else if (working_mode == kWorkingModeMacro) {
            mprintf("macro");
          } else if (working_mode == kWorkingModeAutoClick) {
            mprintf("auto click");
            update_mode(CMD_WORD_ENTER_AUTO_CLICK_MODE);
            uint8_t index = cmd->params.set_mode.auto_click_id;
            update_mode(CMD_WORD_AUTO_CLICK_1 + index);
          } else if (working_mode == kWorkingModeGaming) { 
            set_working_mode(working_mode);
            set_gaming_env(cmd->params.set_mode.enveriment);
            mprintf("working_mode: %d, gaming_env: %x", working_mode, cmd->params.set_mode.enveriment);
            // 发送响应
            notify_current_mode();
          }
          break;
      }
      case CMD_TYPE_SET_AUTOCLICK: {
        uint8_t index = cmd->params.set_autoclick.data[0];
        uint8_t type = cmd->params.set_autoclick.data[1];
        uint8_t count = cmd->params.set_autoclick.data[2];
        uint8_t interval = cmd->params.set_autoclick.data[3];
        uint8_t button = cmd->params.set_autoclick.data[4];
        dm_save_auto_click_data(cmd->params.set_autoclick.data);
        // mprintf("auto click: %d, %d, %d, %d, %d", index, type, count, button, interval);
        break;
      }
      case CMD_TYPE_SET_COMBO:
      {
        dm_save_combo_data(cmd->params.set_combo.index, cmd->params.set_combo.modifier, cmd->params.set_combo.keycode);
        mprintf("combo: %d, %d, %d, %d, %d, %d, %d, %d, ", cmd->params.set_combo.index, cmd->params.set_combo.modifier, cmd->params.set_combo.keycode[0], cmd->params.set_combo.keycode[1], cmd->params.set_combo.keycode[2], cmd->params.set_combo.keycode[3], cmd->params.set_combo.keycode[4], cmd->params.set_combo.keycode[5]);
        break;
      }
      case CMD_TYPE_SET_MACRO:
      {
        dm_save_macro_data(cmd->params.set_macro.index, cmd->params.set_macro.step_count, cmd->params.set_macro.macro_data);
        mprintf("macro: index: %d, step_count: %d", cmd->params.set_macro.index, cmd->params.set_macro.step_count);
        for (int i = 0; i < cmd->params.set_macro.step_count; i++) {
          mprintf("type: %d, key_code: %d", cmd->params.set_macro.macro_data[i].type, cmd->params.set_macro.macro_data[i].operation);
        }
        break;
      }
      case CMD_GET_COMBO_CONFIG: {
        uint8_t send_data[64] = {0};
        uint8_t index = cmd->params.get_config.index;
        uint8_t modifier = 0;
        uint8_t keycode[6] = {0};
        dm_read_combo_data(index, &modifier, keycode);
        
        send_data[0] = index;
        send_data[1] = modifier;
        memcpy(send_data + 2, keycode, 6);
        mprintf("combo: index: %d, modifier: %d, keycode: %d, %d, %d, %d, %d, %d", index, modifier, keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]);
        send_frame(CMD_COMBO_CONFIG_DATA, send_data, 8);
        break;
      }
      case CMD_GET_MACRO_CONFIG: {
        uint8_t send_data[64] = {0};
        uint8_t real_length = 0;
        uint8_t index = cmd->params.get_config.index;
        uint8_t step_count = 0;
        macro_data_t macro_data[MAX_MACRO_STEP];
        dm_read_macro_data(index, &step_count, macro_data);

        send_data[0] = index;
        send_data[1] = step_count;
        for (int i = 0; i < step_count; i++) {
          send_data[i * 2 + 2] = macro_data[i].type;
          send_data[i * 2 + 3] = macro_data[i].operation;
        }
        real_length = step_count * 2 + 2;
        mprintf("macro: index: %d, step_count: %d", index, step_count);
        send_frame(CMD_MACRO_CONFIG_DATA, send_data, real_length);
        break;
      }
      case CMD_GET_AUTOCLICK_CONFIG: {
        uint8_t send_data[64] = {0};
        uint8_t index = cmd->params.get_config.index;
        uint8_t type = 0;
        uint8_t count = 0;
        uint8_t button = 0;
        uint8_t interval = 0;
        uint16_t coor_x = 0;
        uint16_t coor_y = 0;
        uint8_t scroll = 0;
        dm_read_auto_click_data(index, &type, &count, &button, &interval, &coor_x, &coor_y, &scroll);
        send_data[0] = index;
        send_data[1] = type;
        send_data[2] = count;
        send_data[3] = interval;
        send_data[4] = button;
        send_data[5] = coor_x;
        send_data[6] = coor_x >> 8;
        send_data[7] = coor_y;
        send_data[8] = coor_y >> 8;
        send_data[9] = scroll;
        mprintf("auto click: index: %d, type: %d, count: %d, button: %d, interval: %d, coor_x: %d, coor_y: %d, scroll: %d", index, type, count, button, interval, coor_x, coor_y, scroll);
        send_frame(CMD_AUTOCLICK_CONFIG_DATA, send_data, 10);
        break;
      }
      case CMD_TYPE_SET_WAKEUP_TIME: { 
        uint32_t wakeup_time = cmd->params.set_wakeup_time.wakeup_time;
        dm_save_enter_sleep_time(wakeup_time);
        s_enter_wakeup_time = wakeup_time;
        break;
      }
      case CMD_TYPE_GET_WAKEUP_TIME: {
        uint32_t wakeup_time = dm_read_enter_sleep_time();
        uint8_t data[4] = {wakeup_time & 0xFF, (wakeup_time >> 8) & 0xFF, (wakeup_time >> 16) & 0xFF, (wakeup_time >> 24) & 0xFF};
        send_frame(CMD_TYPE_WAKEUP_TIME_DATA, data, 4);
        break;
      }
      case CMD_TYPE_SET_PC_PASSWORD: {
        dm_save_pc_password(cmd->params.set_password.password, cmd->params.set_password.length);
        break;
      }
    }
}

bool update_mode(uint16_t id) {
    // ========== 1. 处理模式切换（不影响环境） ==========
    bool mode_changed = false;
    switch (id) {
        case CMD_WORD_ENTER_OFFICE_MODE:
            s_current_mode = kWorkingModeOffice;
            mode_changed = true;
            break;
        case CMD_WORD_ENTER_GAME_MODE:
            s_current_mode = kWorkingModeGaming;
            mode_changed = true;
            break;
        case CMD_WORD_ENTER_KP_AWAKE_MODE:
            s_current_mode = kWorkingModeKeepAwake;
            exec_start_keep_awake();
            led_start_blink(kLedColorGreen, kLedColorNone);
            mode_changed = true;
            break;
        case CMD_WORD_ENTER_SETTING_MODE:
            s_current_mode = kWorkingModeSetting;
            mode_changed = true;
            break;
        case CMD_WORD_ENTER_MACRO_MODE:
            s_current_mode = kWorkingModeMacro;
            mode_changed = true;
            break;
        case CMD_WORD_ENTER_AUTO_CLICK_MODE:
            s_current_mode = kWorkingModeAutoClick;
            mode_changed = true;
            break;
        case CMD_WORD_RELEASE_ALL_KEYS:
            kb_release_all_keys();
            mode_changed = true;
            break;
    }

    // 模式切换后的清理工作
    if (s_current_mode != kWorkingModeAutoClick) {
        exec_stop_auto_click();
    }
    if (s_current_mode != kWorkingModeKeepAwake) {
        exec_stop_keep_awake();
    }
    if (s_current_mode != kWorkingModeAutoClick && s_current_mode != kWorkingModeKeepAwake) {
        led_stop_blink();
    }

    if (mode_changed) {
      set_working_mode(s_current_mode);
      notify_current_mode();
      return true;
    }

    // ========== 2. 处于 Normal 模式时才处理环境相关命令 ==========
    if (s_current_mode != kWorkingModeOffice && s_current_mode != kWorkingModeGaming) {
        // 非 Normal 模式：仅处理自动点击和宏
        if (s_current_mode == kWorkingModeAutoClick) {
            mprintf("auto click: %d", id);
            exec_auto_click_cmd(id);
            led_start_blink(kLedColorGreen, kLedColorNone);
            return true;
        } else if (s_current_mode == kWorkingModeMacro) {
            mprintf("macro: %d", id);
            exec_macro_cmd(id);
            return true;
        }
        // 其他模式（Setting/KeepAwake）忽略所有命令
        return false;
    }

    if (s_current_mode == kWorkingModeOffice) {
      if (update_working_env(id)) {
        notify_current_mode();
        dm_save_env(current_working_environment, current_gaming_environment);
        return true;
      }
      if (execute_working_command(id)) {
        return true;
      }
    } else if (s_current_mode == kWorkingModeGaming) {
      if (update_gaming_env(id)) {
        notify_current_mode();
        dm_save_env(current_working_environment, current_gaming_environment);
        return true;
      }
      if (execute_gaming_command(id)) {
        return true;
      }
    }

    // 没有任何环境激活，命令无效
    return false;
}
void on_sys_power_on() {
  // set_led_state(kDeviceStateStarting);
}

void on_sys_weakup() {
  set_state_enter_wakeup(s_enter_wakeup_time);
  set_led_state(kDeviceStateWorking);
}

void on_sys_sleep() {
  set_led_state(kDeviceStateSleeping);
}

void on_sys_active() {
  set_led_state(kDeviceStateActive);
}

void on_sys_error() {
  set_led_state(kDeviceStateError);
}

uint32_t get_working_env() {
  return current_working_environment;
}

static void set_working_env(uint32_t working_env) {
  current_working_environment = working_env;
  dm_save_env(current_working_environment, current_gaming_environment);
}

static void set_gaming_env(uint32_t gaming_env) {
  current_gaming_environment = gaming_env;
  dm_save_env(current_working_environment, current_gaming_environment);
}

uint8_t get_working_mode() {
  return s_current_mode;
}

void set_working_mode(uint8_t mode) {
  s_current_mode = mode;
  dm_save_mode(mode);
}

static void notify_current_mode() {
  uint8_t working_mode = get_working_mode();
  uint32_t working_env = current_working_environment;
  uint32_t gaming_env = current_gaming_environment;
  uint8_t data[9] = {working_mode, working_env & 0xFF, (working_env >> 8) & 0xFF, (working_env >> 16) & 0xFF, (working_env >> 24) & 0xFF, \
  gaming_env & 0xFF, (gaming_env >> 8) & 0xFF, (gaming_env >> 16) & 0xFF, (gaming_env >> 24) & 0xFF};
  
  mprintf("1working_mode: %d, working_env: %x, gaming_env: %x\n", working_mode, working_env, gaming_env);
  send_frame(CMD_TYPE_STATUS_DATA, data, 9);
}

static bool update_gaming_env(uint16_t id) {
  bool ret = false;
  switch (id) {
    case CMD_WORD_ENTER_DELTA_FORCE:
    {
      current_gaming_environment = GAMING_ENV_NONE;
      current_gaming_environment |= GAMING_ENV_DELTA_FORCE;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_DELTA_FORCE:
    {
      current_gaming_environment &= ~GAMING_ENV_DELTA_FORCE;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_PUBG: {
      current_gaming_environment = GAMING_ENV_NONE;
      current_gaming_environment |= GAMING_ENV_PUBG;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_PUBG:
    {
      current_gaming_environment &= ~GAMING_ENV_PUBG;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_OVERWATCH: {
      current_gaming_environment = GAMING_ENV_NONE;
      current_gaming_environment |= GAMING_ENV_OW;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_OVERWATCH: {
      current_gaming_environment &= ~GAMING_ENV_OW;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_AREAN_BREAKOUT: {
      current_gaming_environment = GAMING_ENV_NONE;
      current_gaming_environment |= GAMING_ENV_AREAN_BREAKOUT;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_AREAN_BREAKOUT: {
      current_gaming_environment &= ~GAMING_ENV_AREAN_BREAKOUT;
      ret = true;
      break;
    }
    default : ret = false;
  }
  return ret;
}

static bool update_working_env(uint16_t id) {
  bool ret = false;
  switch (id) {
    case CMD_WORD_ENTER_GLOBAL:
    {
      current_working_environment |= WORKING_ENV_GLOBAL;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_GLOBAL:
    {
      current_working_environment &= ~WORKING_ENV_GLOBAL;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_LC_EDA:
    {
      current_working_environment |= WORKING_ENV_LC_EDA;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_LC_EDA:
    {
      current_working_environment &= ~WORKING_ENV_LC_EDA;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_PPT:
    {
      current_working_environment |= WORKING_ENV_PPT;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_PPT:
    {
      current_working_environment &= ~WORKING_ENV_PPT;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_EXCEL:
    {
      current_working_environment |= WORKING_ENV_EXCEL;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_EXCEL:
    {
      current_working_environment &= ~WORKING_ENV_EXCEL;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_WORD:
    {
      current_working_environment |= WORKING_ENV_WORD;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_WORD:
    {
      current_working_environment &= ~WORKING_ENV_WORD;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_VSCODE:
    {
      current_working_environment |= WORKING_ENV_VSCODE;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_VSCODE:
    {
      current_working_environment &= ~WORKING_ENV_VSCODE;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_SOLIDWORKS:
    {
      current_working_environment |= WORKING_ENV_SOLIDWORKS;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_SOLIDWORKS:
    {
      current_working_environment &= ~WORKING_ENV_SOLIDWORKS;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_PS:
    {
      current_working_environment |= WORKING_ENV_PS;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_PS:
    {
      current_working_environment &= ~WORKING_ENV_PS;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_EDGE:
    {
      current_working_environment |= WORKING_ENV_EDGE;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_EDGE:
    {
      current_working_environment &= ~WORKING_ENV_EDGE;
      ret = true;
      break;
    }
    case CMD_WORD_ENTER_KB_MS:
    {
      current_working_environment |= WORKING_ENV_KB_MS;
      ret = true;
      break;
    }
    case CMD_WORD_EXIT_KB_MS:
    {
      current_working_environment &= ~WORKING_ENV_KB_MS;
      ret = true;
      break;
    }
    default : ret = false;
  }
  return ret;
}


/**
 * @brief 尝试切换游戏环境（处理所有 GAMING_ENV_XXX 的进入/退出命令）
 * @return true 表示 id 匹配某个游戏环境切换命令且切换成功
 */
static bool try_switch_gaming_env(uint16_t id) {
    // 假设 update_gaming_env 内部处理所有 GAMING_ENV_* 的切换
    // 并返回 true 如果 id 是切换命令
    if (update_gaming_env(id)) {
        return true;
    }
    return false;
}

/**
 * @brief 尝试切换工作环境（处理所有 WORKING_ENV_XXX 的进入/退出命令）
 */
static bool try_switch_working_env(uint16_t id) {
    if (update_working_env(id)) {
        return true;
    }
    return false;
}

/**
 * @brief 执行游戏环境下的具体命令（根据当前游戏环境位掩码）
 */
static bool execute_gaming_command(uint16_t id) {
    if (current_gaming_environment & GAMING_ENV_DELTA_FORCE) {
        if (exec_delta_force_cmd(id)) return true;
    }
    if (current_gaming_environment & GAMING_ENV_PUBG) {
        if (exec_pubg_cmd(id)) return true;
    }
    if (current_gaming_environment & GAMING_ENV_OW) {
        if (exec_overwatch_cmd(id)) return true;
    }
    if (current_gaming_environment & GAMING_ENV_AREAN_BREAKOUT) {
        if (exec_arena_breakout_cmd(id)) return true;
    }
    // 可扩展其他游戏环境
    return false;
}

/**
 * @brief 执行工作环境下的具体命令（根据当前工作环境位掩码）
 */
static bool execute_working_command(uint16_t id) {
    if (current_working_environment & WORKING_ENV_GLOBAL) {
        if (exec_global_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_LC_EDA) {
        if (exec_lc_eda_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_PPT) {
        if (exec_ppt_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_EXCEL) {
        if (exec_excel_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_WORD) {
        if (exec_word_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_VSCODE) {
        if (exec_vscode_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_SOLIDWORKS) {
        if (exec_sw_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_PS) {
        if (exec_ps_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_EDGE) {
        if (exec_edge_cmd(id)) return true;
    }
    if (current_working_environment & WORKING_ENV_KB_MS) {
        if (exec_kb_ms_cmd(id)) return true;
    }

    return false;
}