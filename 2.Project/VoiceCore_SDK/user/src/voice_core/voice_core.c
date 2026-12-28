#include "voice_core.h"
#include "user_ch9329.h"
#include "user_config.h"
#include "user_event.h"
#include "user_player.h"
#include "hid_protocol.h"
#include "analog_device.h"
#include "uni_hal_reset.h"
#include "display.h"
#include "icons.h"
#include "ui.h"
#include "uni_nlu.h"
#include "voice_default_actions.h"
#include <stdio.h>
#include <string.h>

#define TAG "VOICE_CORE"

working_mode_enum current_environment = WORKING_ENV_NONE;

static QueueHandle_t s_custom_setting_queue = NULL;
static working_mode_enum s_working_mode = WORKING_ENV_NONE;;

typedef enum {
  VOICE_EXEC_IGNORED = 0,
  VOICE_EXEC_OK,
  VOICE_EXEC_FAIL,
} voice_exec_result_t;

static uint8_t s_voice_mode_count = 0;
static uint8_t s_active_voice_mode = 0;
static bool s_update_flag = false;
static uint8_t s_update_countdown_seconds = 10;

static int  s_execute_fixed_action(const char *cmd);
static int  s_execute_voice_command(const char *recognized_cmd);
static bool s_exec_voice_action(const uint8_t *record, uint8_t len);
static bool s_exec_voice_combo(const uint8_t *record, uint8_t len);
static bool s_exec_voice_macro(const uint8_t *record, uint8_t len);
static bool s_nlu_get_field(uint8_t index, const char *key, char *out, size_t out_len);
static int  s_nlu_find_index(const char *cmd);
static bool s_nlu_is_system_cmd(uint8_t index);
static bool s_voice_mode_read(uint8_t index, uint8_t *trigger, uint8_t *mask);
static int  s_voice_mode_find_trigger(uint8_t cmd_index);
static bool s_voice_mode_allowed(uint8_t cmd_index);
static void s_voice_mode_send_active(void);
static void s_voice_core_task(void *args);


static void _audio_play_start_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_audio_play_t *play_event = NULL;
}

static void _audio_play_end_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_audio_end_t *end_event = NULL;
}

static void _goto_sleeping_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_goto_sleeping_t *sleeping_event = NULL;
  ui_update_wake_state(UI_STATUS_SLEEPING);
  ui_update_emote(UI_EMOTE_SLEEP);
}

static void _goto_awakened_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_goto_awakend_t *awakened_event = NULL;
  ui_update_wake_state(UI_STATUS_AWAKENED);
  ui_update_emote(UI_EMOTE_WAKE);
}

static void _custom_setting_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_custom_setting_t *setting = NULL;
  if (context) {
    custom_setting_data_t data;
    setting = &context->custom_setting;

    strcpy(data.cmd, setting->cmd);
    strcpy(data.word_str, setting->word_str);

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    // xQueueSendFromISR(s_custom_setting_queue, setting->cmd, &xHigherPriorityTaskWoken);
    xQueueSendFromISR(s_custom_setting_queue, &data, &xHigherPriorityTaskWoken);
    // xQueueSendFromISR(*ui_get_cmd_word_queue(), setting->word_str, &xHigherPriorityTaskWoken);
    // user_player_reply_list_random(setting->reply_files);
  }
}

// 注册事件回调
static void _register_event_callback(void) {
  user_event_subscribe_event(USER_AUDIO_PLAY_START, _audio_play_start_cb);
  user_event_subscribe_event(USER_AUDIO_PLAY_END, _audio_play_end_cb);
  user_event_subscribe_event(USER_CUSTOM_SETTING, _custom_setting_cb);
  user_event_subscribe_event(USER_GOTO_SLEEPING, _goto_sleeping_cb);
  user_event_subscribe_event(USER_GOTO_AWAKENED, _goto_awakened_cb);
}

// 创建VoiceCore主任务
static void create_voice_core_task() {
  uni_pthread_t pid;
  thread_param param;
  param.stack_size = STACK_NORMAL_SIZE;
  param.priority   = OS_PRIORITY_HIGH;
  strncpy(param.task_name, "voice_core_task", sizeof(param.task_name) - 1);
  uni_pthread_create(&pid, &param, s_voice_core_task, NULL);
}

// 主任务
static void s_voice_core_task(void *args) {
  // char voice_cmd[16];
  // parsed_cmd_t host_cmd;
  hid_cmd_msg_t host_msg;
  custom_setting_data_t data;
  int cmd_exe_result = VOICE_EXEC_IGNORED;
  uint16_t reset_counter = 0;

  while (1) {
    if (s_update_flag == false) {
      if (xQueueReceive(s_custom_setting_queue, &data, 0) == pdTRUE) {
        /* 识别到的原始命令 -> 模式过滤/自定义动作 -> 执行目标操作 */
        cmd_exe_result = s_execute_voice_command(data.cmd);
        if (cmd_exe_result == VOICE_EXEC_OK) {
          xQueueSend(*ui_get_cmd_word_queue(), data.word_str, 0);
          ui_notify();
        } else if (cmd_exe_result == VOICE_EXEC_FAIL) {
          xQueueSend(*ui_get_cmd_word_queue(), CMD_WORD_EXE_ERROR, 0);
          ui_notify();
        }
        /* VOICE_EXEC_IGNORED: 当前模式下不允许，静默忽略 */
        cmd_exe_result = VOICE_EXEC_IGNORED;
      }

      if (xQueueReceive(g_host_cmd_queue, &host_msg, 0) == pdTRUE) {
              handle_parsed_cmd(&host_msg);
              /* 关键：无论解析成功与否，都必须归还池块 */
              hid_cmd_release(&host_msg);
          }

      switch (s_working_mode) {
        case WORKING_MODE_NONE: {
          // update_mode(data);
          break;
        }
        case WORKING_MODE_KEEP_AWAKE: {
          exec_keep_awake();
          break;
        }
        case WORKING_MODE_AUTO_CLICK: {
          if (!exec_auto_click()) {
            // 执行结束
            s_working_mode = WORKING_MODE_NONE;
          }
          break;
        }
      }
    } else {
      /* Countdown shown by the UI, plus a short hold so the "更新中..."
       * screen is visible before the update circuit resets the system.
       * The task loop runs every 100 ms. */
      if (reset_counter == 0) {
        reset_counter = (uint16_t)s_update_countdown_seconds * 10u + 20u;
      }
      reset_counter--;
      if (reset_counter == 0) {
        uni_hal_reset_system();
      }
    }
     vTaskDelay(100);
  }
}


int voice_core_init(void) {
  chip_conifg_t ch9329_info = {};
  init_ch9329();
  init_hid_protocol();
  init_data_manager();
  s_voice_mode_count = dm_read_voice_mode_count();
  if (s_voice_mode_count > VOICE_MODE_MAX) {
    s_voice_mode_count = 0;
  }
  s_active_voice_mode = 0;
  ui_set_saved_display_mode(dm_read_display_mode());
  init_ui();
  vTaskDelay(300);
  ch9329_info = ch9329_get_chip_info();
  if (ch9329_info.uart_baud != 115200) {
    ui_update_connect_state(UI_STATUS_TRANS_ERR);
  }

  dm_read_gaming_env(&current_environment);
  

  s_custom_setting_queue = xQueueCreate(1, sizeof(custom_setting_data_t));

  create_voice_core_task();
  // create_cmd_handle_task();
  // 注册事件回调
  _register_event_callback();
  // 禁用语音播放
  user_player_shutup_mode();
  return 0;
}

/* ------------------------------------------------------------------
 * 语音指令 -> 自定义动作
 * ------------------------------------------------------------------ */

/* 从 uni_nlu_content.h 的 JSON 串中提取字符串字段（asr / cmd）。 */
static bool s_nlu_get_field(uint8_t index, const char *key, char *out, size_t out_len) {
  const char *json = NULL;
  char pattern[16];
  const char *begin = NULL;
  const char *end = NULL;
  size_t len = 0;
  size_t key_len = 0;
  size_t pattern_len = 0;

  if (out == NULL || out_len == 0 || key == NULL) {
    return false;
  }
  out[0] = '\0';
  json = uni_nlu_get_content_string((int)index);
  if (json == NULL) {
    return false;
  }

  /* 构造 "key":"，避免依赖 snprintf（部分嵌入式 libc 未提供） */
  key_len = strlen(key);
  if (key_len + 5 > sizeof(pattern)) {
    return false;
  }
  pattern[0] = '"';
  memcpy(&pattern[1], key, key_len);
  pattern[key_len + 1] = '"';
  pattern[key_len + 2] = ':';
  pattern[key_len + 3] = '"';
  pattern[key_len + 4] = '\0';
  pattern_len = key_len + 4;

  begin = strstr(json, pattern);
  if (begin == NULL) {
    return false;
  }
  begin += pattern_len;
  end = strchr(begin, '"');
  if (end == NULL) {
    return false;
  }

  len = (size_t)(end - begin);
  if (len >= out_len) {
    len = out_len - 1;
  }
  memcpy(out, begin, len);
  out[len] = '\0';
  return true;
}

/* 根据 cmd 字符串找回 uni_nlu_content.h 中的索引。 */
static int s_nlu_find_index(const char *cmd) {
  int total = uni_nlu_get_content_count();
  char tmp[24];
  int i = 0;

  if (cmd == NULL) {
    return -1;
  }
  for (i = 0; i < total; i++) {
    if (s_nlu_get_field((uint8_t)i, "cmd", tmp, sizeof(tmp)) &&
        0 == strcmp(tmp, cmd)) {
      return i;
    }
  }
  return -1;
}

/* 固定操作指令：操作和模式归属均由固件固定，不允许自定义。 */
static bool s_nlu_is_system_cmd(uint8_t index) {
  char cmd[20];
  if (!s_nlu_get_field(index, "cmd", cmd, sizeof(cmd))) {
    return false;
  }
  return 0 == strcmp(cmd, "wakeup_uni") ||
         0 == strcmp(cmd, "exitUni") ||
         0 == strcmp(cmd, "toKeepAwake") ||
         0 == strcmp(cmd, "toAutoClick") ||
         0 == strcmp(cmd, "inputPassword");
}

/* Platform-fixed voice commands. Product-specific default actions belong in
 * voice_default_actions.c, not here. */
static int s_execute_fixed_action(const char *cmd) {
  if (cmd == NULL) {
    return VOICE_EXEC_FAIL;
  }

  if (0 == uni_strcmp(cmd, CMD_TO_KEEP_AWAKE)) {
    ui_update_working_state(UI_STATUS_AUTO);
    s_working_mode = WORKING_MODE_KEEP_AWAKE;
    return VOICE_EXEC_OK;
  }
  if (0 == uni_strcmp(cmd, CMD_TO_AUTO_CLICK)) {
    s_working_mode = WORKING_MODE_AUTO_CLICK;
    ad_update_auto_click_env();
    return VOICE_EXEC_OK;
  }
  if (0 == uni_strcmp(cmd, CMD_UNLOCK_DEVICE)) {
    exec_unlock_device();
    return VOICE_EXEC_OK;
  }
  if (0 == uni_strcmp(cmd, "wakeup_uni") ||
      0 == uni_strcmp(cmd, "exitUni") ||
      0 == uni_strcmp(cmd, CMD_TO_MACRO)) {
    return VOICE_EXEC_OK;
  }

  return VOICE_EXEC_FAIL;
}

static void s_macro_add_key(uint8_t keys[6], uint8_t code) {
  int i;
  if (code == 0) {
    return;
  }
  for (i = 0; i < 6; i++) {
    if (keys[i] == code) {
      return;
    }
  }
  for (i = 0; i < 6; i++) {
    if (keys[i] == 0) {
      keys[i] = code;
      return;
    }
  }
}

static void s_macro_remove_key(uint8_t keys[6], uint8_t code) {
  int i;
  int j;
  for (i = 0; i < 6; i++) {
    if (keys[i] == code) {
      for (j = i; j < 5; j++) {
        keys[j] = keys[j + 1];
      }
      keys[5] = 0;
      return;
    }
  }
}

/* 组合键记录：[1][modifier][key0..key5] */
static bool s_exec_voice_combo(const uint8_t *record, uint8_t len) {
  uint8_t modifier = 0;
  uint8_t keys[6] = {0};
  uint8_t zero[6] = {0};
  bool has_key = false;
  int i;

  if (record == NULL || len < 8) {
    return false;
  }
  modifier = record[1];
  memcpy(keys, &record[2], 6);
  for (i = 0; i < 6; i++) {
    if (keys[i] != 0) {
      has_key = true;
      break;
    }
  }
  if (!has_key && modifier == 0) {
    return false;
  }

  ch9329_send_kb_data((hid_keyboard_modifier_bm_t)modifier, keys);
  vTaskDelay(DEVICE_CLICK_INTERVAL_MS);
  ch9329_send_kb_data(0, zero);
  return true;
}

/* 宏记录：[2][step_count][step_type][data]... */
static bool s_exec_voice_macro(const uint8_t *record, uint8_t len) {
  uint8_t count = 0;
  uint8_t modifier = 0;
  uint8_t keys[6] = {0};
  uint8_t zero[6] = {0};
  int i;

  if (record == NULL || len < 2) {
    return false;
  }
  count = record[1];
  if (count == 0 || count > MAX_VOICE_MACRO_STEP ||
      (uint16_t)(2 + (uint16_t)count * 2) > len) {
    return false;
  }

  for (i = 0; i < count; i++) {
    const uint8_t step_type = record[2 + i * 2];
    const uint8_t data = record[3 + i * 2];

    switch (step_type) {
      case KEY_DOWN:
        s_macro_add_key(keys, data);
        break;
      case KEY_UP:
        s_macro_remove_key(keys, data);
        break;
      case DELAY:
        ch9329_send_kb_data((hid_keyboard_modifier_bm_t)modifier, keys);
        if (data > 0) {
          vTaskDelay((uint32_t)data * 10);
        }
        continue;
      case MODIFY_DOWN:
        modifier |= data;
        break;
      case MODIFY_UP:
        modifier &= (uint8_t)~data;
        break;
      default:
        break;
    }

    ch9329_send_kb_data((hid_keyboard_modifier_bm_t)modifier, keys);
    vTaskDelay(10);
  }

  ch9329_send_kb_data(0, zero);
  return true;
}

static bool s_exec_voice_action(const uint8_t *record, uint8_t len);

/* 多媒体记录：[3][media_code:4][LE] */
static bool s_exec_voice_media(const uint8_t *record, uint8_t len) {
  uint32_t code;

  if (record == NULL || len < 5) {
    return false;
  }
  code = (uint32_t)record[1] |
         ((uint32_t)record[2] << 8) |
         ((uint32_t)record[3] << 16) |
         ((uint32_t)record[4] << 24);
  if (code == 0) {
    return false;
  }

  ch9329_send_kb_media_data(code);
  vTaskDelay(DEVICE_CLICK_INTERVAL_MS);
  ch9329_send_kb_media_data(MEDIA_KEY_CODE_RELEASE);
  return true;
}

static bool s_exec_voice_action(const uint8_t *record, uint8_t len) {
  if (record == NULL || len < 1) {
    return false;
  }
  if (record[0] == VOICE_ACTION_TYPE_COMBO) {
    return s_exec_voice_combo(record, len);
  }
  if (record[0] == VOICE_ACTION_TYPE_MACRO) {
    return s_exec_voice_macro(record, len);
  }
  if (record[0] == VOICE_ACTION_TYPE_MEDIA) {
    return s_exec_voice_media(record, len);
  }
  return false;
}


static bool s_voice_mode_read(uint8_t index, uint8_t *trigger, uint8_t *mask) {
  return dm_read_voice_mode(index, trigger, mask);
}

static int s_voice_mode_find_trigger(uint8_t cmd_index) {
  uint8_t i;
  uint8_t trigger = 0xFF;
  uint8_t mask[VOICE_MODE_MASK_BYTES];

  for (i = 0; i < s_voice_mode_count && i < VOICE_MODE_MAX; i++) {
    if (s_voice_mode_read(i, &trigger, mask) && trigger == cmd_index) {
      return i;
    }
  }
  return -1;
}

static bool s_voice_mode_allowed(uint8_t cmd_index) {
  uint8_t trigger = 0xFF;
  uint8_t mask[VOICE_MODE_MASK_BYTES];

  if (s_voice_mode_count == 0) {
    return true;
  }
  if (s_active_voice_mode >= s_voice_mode_count) {
    s_active_voice_mode = 0;
  }
  if (!s_voice_mode_read(s_active_voice_mode, &trigger, mask)) {
    return true;  // incomplete configuration: don't lock the user out
  }
  if (cmd_index >= VOICE_MODE_MASK_BYTES * 8) {
    return false;
  }
  return (mask[cmd_index / 8] & (1u << (cmd_index % 8))) != 0;
}

static void s_voice_mode_send_active(void) {
  uint8_t data[2];
  data[0] = s_active_voice_mode;
  data[1] = s_voice_mode_count;
  send_frame(CMD_ACTIVE_VOICE_MODE_DATA, data, 2);
}

/* 识别到的 cmd：模式过滤 -> 模式切换/自定义动作 -> 原始内置操作。 */
static int s_execute_voice_command(const char *recognized_cmd) {
  uint8_t record[VOICE_ACTION_RECORD_MAX];
  uint8_t record_len = 0;
  int source = -1;
  int mode = -1;

  if (recognized_cmd == NULL) {
    return VOICE_EXEC_FAIL;
  }

  source = s_nlu_find_index(recognized_cmd);
  if (source < 0) {
    return VOICE_EXEC_IGNORED;
  }

  /* Platform-fixed commands always work, regardless of voice mode. */
  if (s_nlu_is_system_cmd((uint8_t)source)) {
    return s_execute_fixed_action(recognized_cmd);
  }

  /* Mode trigger commands are always available and only switch mode. */
  mode = s_voice_mode_find_trigger((uint8_t)source);
  if (mode >= 0) {
    s_active_voice_mode = (uint8_t)mode;
    s_voice_mode_send_active();
    return VOICE_EXEC_OK;
  }

  /* Only commands whitelisted for the active mode may run. */
  if (!s_voice_mode_allowed((uint8_t)source)) {
    return VOICE_EXEC_IGNORED;
  }

  /* 1. Host-saved custom combo/macro/media takes precedence. */
  if (dm_read_voice_action((uint8_t)source, record, sizeof(record), &record_len) &&
      record_len > 0 &&
      (record[0] == VOICE_ACTION_TYPE_COMBO ||
       record[0] == VOICE_ACTION_TYPE_MACRO ||
       record[0] == VOICE_ACTION_TYPE_MEDIA)) {
    if (s_exec_voice_action(record, record_len)) {
      return VOICE_EXEC_OK;
    }
  }

  /* 2. Optional developer-defined default action. */
  if (voice_default_action_execute(recognized_cmd)) {
    return VOICE_EXEC_OK;
  }

  /* 3. Generic firmware has no built-in voice command operation. */
  return VOICE_EXEC_IGNORED;
}

/* Chunked voice-action transfer state. */
static uint8_t s_va_upload[VOICE_ACTION_RECORD_MAX];
static uint16_t s_va_upload_total = 0;
static uint16_t s_va_upload_received = 0;
static uint8_t s_va_upload_index = 0;
static bool s_va_upload_active = false;

static void s_send_voice_action_chunk(uint8_t index, const uint8_t *record,
                                      uint16_t total, uint16_t offset) {
  uint8_t data[6 + VOICE_ACTION_CHUNK_MAX];
  uint16_t chunk;

  if (record == NULL || offset >= total) {
    return;
  }
  chunk = total - offset;
  if (chunk > VOICE_ACTION_CHUNK_MAX) {
    chunk = VOICE_ACTION_CHUNK_MAX;
  }

  data[0] = index;
  data[1] = (uint8_t)(total & 0xFF);
  data[2] = (uint8_t)((total >> 8) & 0xFF);
  data[3] = (uint8_t)(offset & 0xFF);
  data[4] = (uint8_t)((offset >> 8) & 0xFF);
  data[5] = (uint8_t)chunk;
  memcpy(&data[6], &record[offset], chunk);
  send_frame(CMD_VOICE_ACTION_CHUNK_DATA, data, (uint8_t)(6 + chunk));
}

static bool s_voice_action_record_valid(const uint8_t *record, uint16_t len) {
  uint8_t count;

  if (record == NULL || len < 1) {
    return false;
  }
  if (record[0] == VOICE_ACTION_TYPE_COMBO) {
    return len == 8;
  }
  if (record[0] == VOICE_ACTION_TYPE_MACRO) {
    if (len < 2) {
      return false;
    }
    count = record[1];
    return count > 0 && count <= MAX_VOICE_MACRO_STEP &&
           (uint16_t)(2 + (uint16_t)count * 2) == len;
  }
  if (record[0] == VOICE_ACTION_TYPE_MEDIA) {
    uint32_t code;
    if (len != 5) {
      return false;
    }
    code = (uint32_t)record[1] |
           ((uint32_t)record[2] << 8) |
           ((uint32_t)record[3] << 16) |
           ((uint32_t)record[4] << 24);
    return code != 0;
  }
  if (record[0] == VOICE_ACTION_TYPE_DEFAULT) {
    return len == 1;
  }
  return false;
}

void handle_parsed_cmd(const hid_cmd_msg_t *msg) {
    LOGT(TAG, "voice core received cmd: %d\n", msg->cmd_type);
    if (msg == NULL) return;
    ui_update_connect_state(UI_STATUS_CONNECT);
    LOGT(TAG, "voice core received cmd: 0x%02x len=%u\n",
         msg->cmd_type, msg->data_len);

    switch (msg->cmd_type) {

      case CMD_TYPE_GET_VERSION: {
          uint8_t data[5] = {VOICE_CORE_TYPE,
                            VOICE_CORE_VERSION_1, VOICE_CORE_VERSION_2,
                            VOICE_CORE_VERSION_3, VOICE_CORE_VERSION_4};
          send_frame(CMD_TYPE_VERSION_DATA, data, 5);
          break;
      }

      case CMD_TYPE_GET_STATUS: {
          uint8_t  working_mode = 0;
          uint32_t working_env  = current_environment;
          uint32_t gaming_env   = current_environment;
          uint8_t  data[9] = {
              working_mode,
              working_env & 0xFF, (working_env >> 8) & 0xFF,
              (working_env >> 16) & 0xFF, (working_env >> 24) & 0xFF,
              gaming_env & 0xFF, (gaming_env >> 8) & 0xFF,
              (gaming_env >> 16) & 0xFF, (gaming_env >> 24) & 0xFF
          };
          send_frame(CMD_TYPE_STATUS_DATA, data, 9);
          break;
      }

      case CMD_TYPE_SET_MODE: {
          uint8_t  working_mode, auto_click_id;
          uint32_t working_env, gaming_env;
          if (!hid_get_set_mode(msg, &working_mode, &auto_click_id,
                                &working_env, &gaming_env)) {
              LOGT(TAG, "SET_MODE short\n");
              break;
          }
          /* 原 SET_MODE 业务逻辑；变量已带语义，无需再关心偏移 */
          (void)working_mode; (void)auto_click_id;
          (void)working_env;  (void)gaming_env;
          break;
      }

      case CMD_TYPE_SET_COMBO: {
          uint8_t index, modifier, keycode[6];
          if (!hid_get_set_combo(msg, &index, &modifier, keycode)) {
              LOGT(TAG, "SET_COMBO short\n");
              break;
          }
          dm_save_combo_data(index, modifier, keycode);
          break;
      }

      case CMD_TYPE_SET_MACRO: {
          uint8_t index, step_count;
          const uint8_t *macro_raw = NULL;
          if (!hid_get_set_macro(msg, &index, &step_count, &macro_raw)) {
              LOGT(TAG, "SET_MACRO short/truncated\n");
              break;
          }
          /* macro_raw 指向池块，必须在 hid_cmd_release 之前消费完。
          * 每步 2 字节，小端：
          *   for (i = 0; i < step_count; i++) {
          *       uint16_t s = macro_raw[i*2] | (macro_raw[i*2+1] << 8);
          *       ...
          *   }
          */
          dm_save_macro_data(index, step_count, macro_raw);
          break;
      }

      case CMD_TYPE_SET_AUTOCLICK: {
          uint8_t data[10];
          if (!hid_get_set_autoclick(msg, data)) {
              LOGT(TAG, "SET_AUTOCLICK short\n");
              break;
          }
          dm_save_auto_click_data(data);
          break;
      }

      case CMD_TYPE_SET_WAKEUP_TIME: {
          uint32_t wakeup_time;
          if (!hid_get_set_wakeup_time(msg, &wakeup_time)) {
              LOGT(TAG, "SET_WAKEUP_TIME short\n");
              break;
          }
          (void)wakeup_time;
          break;
      }

      case CMD_TYPE_GET_WAKEUP_TIME: {
          uint32_t wakeup_time = 3600;
          uint8_t  data[4] = { wakeup_time & 0xFF, (wakeup_time >> 8) & 0xFF,
                              (wakeup_time >> 16) & 0xFF, (wakeup_time >> 24) & 0xFF };
          send_frame(CMD_TYPE_WAKEUP_TIME_DATA, data, 4);
          break;
      }

      case CMD_SET_PC_PASSWORD: {
          uint8_t pwd_len = msg->payload[0];
          if (pwd_len == 0 || pwd_len > PC_PASSWORD_LEN) break;
          uint8_t password[PC_PASSWORD_LEN];
          memcpy(password, &msg->payload[1], pwd_len);

          dm_save_pc_password(pwd_len, password);
          break;
      }
      case CMD_GET_DISPLAY_MODE: {
          uint8_t mode = ui_get_main_area_mode();
          send_frame(CMD_DISPLAY_MODE_DATA, &mode, 1);
          break;
      }

      case CMD_SET_DISPLAY_MODE: {
          if (msg->data_len < 1) {
              LOGT(TAG, "SET_DISPLAY_MODE short\n");
              break;
          }
          uint8_t mode = msg->payload[0];
          dm_save_display_mode(mode);
          ui_update_main_area_mode(mode);
          break;
      }

      case CMD_TYPE_PREPARE_UPDATE:{
          uint8_t countdown_seconds = 10;
          if (msg->payload != NULL && msg->data_len >= 1) {
              countdown_seconds = msg->payload[0];
          }
          if (countdown_seconds == 0 || countdown_seconds > 60) {
              countdown_seconds = 10;
          }
          s_update_countdown_seconds = countdown_seconds;
          // 拉低模拟开关，导通升级电路
          user_gpio_set_value(SWITCH_SIGNAL_GPIO, 0);
          s_update_flag = true;
          ui_enter_update_mode(countdown_seconds);
          break;
      }
      case CMD_SET_TIME: {
        uint16_t year = 0;
        uint8_t month =0;
        uint8_t day = 0;
        uint8_t hour = 0;
        uint8_t minute = 0;
        uint8_t second = 0;

        hid_get_clock(msg, &year, &month, &day, &hour, &minute, &second);
        ui_update_clock_data(year, month, day, hour, minute, second);
        /* The device starts with the sleep emote.  Once the host provides a
         * valid time, honour the saved clock-mode setting. */
        ui_apply_saved_display_mode();
        break;
      }

      case CMD_GET_COMBO_CONFIG: {
          uint8_t index;
          uint8_t modifier = 0;
          uint8_t keycode[6] = {0};
          uint8_t data[8];

          if (!hid_get_config(msg, &index)) {
              LOGT(TAG, "GET_COMBO_CONFIG short\n");
              break;
          }
          dm_read_combo_data(index, &modifier, keycode);
          data[0] = index;
          data[1] = modifier;
          memcpy(&data[2], keycode, 6);
          send_frame(CMD_COMBO_CONFIG_DATA, data, sizeof(data));
          break;
      }

      case CMD_GET_MACRO_CONFIG: {
          uint8_t index;
          uint8_t step_count = 0;
          macro_data_t steps[MAX_MACRO_STEP];
          uint8_t data[2 + MAX_MACRO_STEP * 2];
          uint8_t i;

          if (!hid_get_config(msg, &index)) {
              LOGT(TAG, "GET_MACRO_CONFIG short\n");
              break;
          }
          memset(steps, 0, sizeof(steps));
          dm_read_macro_data(index, &step_count, steps);
          if (step_count > MAX_MACRO_STEP) {
              step_count = MAX_MACRO_STEP;
          }
          data[0] = index;
          data[1] = step_count;
          for (i = 0; i < step_count; i++) {
              data[2 + i * 2] = (uint8_t)steps[i].type;
              data[3 + i * 2] = steps[i].operation;
          }
          send_frame(CMD_MACRO_CONFIG_DATA, data, (uint8_t)(2 + step_count * 2));
          break;
      }

      case CMD_GET_AUTOCLICK_CONFIG: {
          uint8_t index;
          uint8_t type = 0;
          uint8_t count = 0;
          uint8_t button = 0;
          uint8_t interval_10ms = 0;
          uint8_t scroll = 0;
          uint16_t x = 0;
          uint16_t y = 0;
          uint8_t data[10];

          if (!hid_get_config(msg, &index)) {
              LOGT(TAG, "GET_AUTOCLICK_CONFIG short\n");
              break;
          }
          dm_read_auto_click_data(index, &type, &count, &button,
                                  &interval_10ms, &x, &y, &scroll);
          data[0] = index;
          data[1] = type;
          data[2] = count;
          data[3] = interval_10ms;
          data[4] = button;
          if (type == kAutoClickTypeKeyboard) {
              send_frame(CMD_AUTOCLICK_CONFIG_DATA, data, 5);
          } else {
              data[5] = (uint8_t)(x & 0xFF);
              data[6] = (uint8_t)((x >> 8) & 0xFF);
              data[7] = (uint8_t)(y & 0xFF);
              data[8] = (uint8_t)((y >> 8) & 0xFF);
              data[9] = scroll;
              send_frame(CMD_AUTOCLICK_CONFIG_DATA, data, sizeof(data));
          }
          break;
      }

      case CMD_GET_VOICE_COMMAND_COUNT: {
          uint8_t total = (uint8_t)uni_nlu_get_content_count();
          send_frame(CMD_VOICE_COMMAND_COUNT_DATA, &total, 1);
          break;
      }

      case CMD_GET_VOICE_COMMAND: {
          char cmd[20];
          char asr[24];
          uint8_t record[VOICE_ACTION_RECORD_MAX];
          uint8_t record_len = 0;
          uint8_t action_type = VOICE_ACTION_TYPE_DEFAULT;
          uint8_t cmd_len = 0;
          uint8_t asr_len = 0;
          uint8_t data[64];
          uint8_t pos = 0;
          uint8_t index = 0;
          int total = uni_nlu_get_content_count();

          if (msg->data_len < 1 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          if (index >= total) {
              break;
          }
          if (!s_nlu_get_field(index, "cmd", cmd, sizeof(cmd))) {
              cmd[0] = '\0';
          }
          if (!s_nlu_get_field(index, "asr", asr, sizeof(asr))) {
              asr[0] = '\0';
          }
          if (!s_nlu_is_system_cmd(index) &&
              dm_read_voice_action(index, record, sizeof(record), &record_len) &&
              record_len > 0) {
              action_type = record[0];
          }

          cmd_len = (uint8_t)strlen(cmd);
          asr_len = (uint8_t)strlen(asr);
          data[pos++] = index;
          data[pos++] = (uint8_t)total;
          data[pos++] = action_type;
          data[pos++] = cmd_len;
          memcpy(&data[pos], cmd, cmd_len);
          pos += cmd_len;
          data[pos++] = asr_len;
          memcpy(&data[pos], asr, asr_len);
          pos += asr_len;

          send_frame(CMD_VOICE_COMMAND_DATA, data, pos);
          break;
      }

      case CMD_GET_VOICE_ACTION: {
          uint8_t index = 0;
          uint8_t record[VOICE_ACTION_RECORD_MAX];
          uint8_t record_len = 0;
          uint8_t data[2 + VOICE_ACTION_RECORD_MAX];

          if (msg->data_len < 1 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          if (s_nlu_is_system_cmd(index) ||
              !dm_read_voice_action(index, record, sizeof(record), &record_len) ||
              record_len == 0) {
              record[0] = VOICE_ACTION_TYPE_DEFAULT;
              record_len = 1;
          }

          if (record_len <= VOICE_ACTION_SINGLE_MAX) {
              data[0] = index;
              data[1] = record_len;
              memcpy(&data[2], record, record_len);
              send_frame(CMD_VOICE_ACTION_DATA, data, (uint8_t)(2 + record_len));
          } else {
              s_send_voice_action_chunk(index, record, record_len, 0);
          }
          break;
      }

      case CMD_GET_VOICE_ACTION_CHUNK: {
          uint8_t index = 0;
          uint8_t record[VOICE_ACTION_RECORD_MAX];
          uint8_t record_len = 0;
          uint16_t offset = 0;
          uint16_t requested = 0;

          if (msg->data_len < 5 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          offset = (uint16_t)msg->payload[1] |
                   ((uint16_t)msg->payload[2] << 8);
          requested = (uint16_t)msg->payload[3] |
                      ((uint16_t)msg->payload[4] << 8);

          if (s_nlu_is_system_cmd(index) ||
              !dm_read_voice_action(index, record, sizeof(record), &record_len) ||
              record_len == 0) {
              record[0] = VOICE_ACTION_TYPE_DEFAULT;
              record_len = 1;
          }
          if (offset >= record_len) {
              break;
          }
          (void)requested;
          s_send_voice_action_chunk(index, record, record_len, offset);
          break;
      }

      case CMD_SET_VOICE_ACTION: {
          uint8_t index = 0;
          uint8_t record_len = 0;
          const uint8_t *record = NULL;
          int total = uni_nlu_get_content_count();

          if (msg->data_len < 3 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          record_len = msg->payload[1];
          if (index >= total ||
              s_nlu_is_system_cmd(index) ||
              record_len == 0 ||
              record_len > VOICE_ACTION_RECORD_MAX ||
              (uint16_t)(2 + record_len) > msg->data_len) {
              break;
          }
          record = &msg->payload[2];

          if (record[0] == VOICE_ACTION_TYPE_COMBO) {
              if (record_len != 8) {
                  break;
              }
          } else if (record[0] == VOICE_ACTION_TYPE_MACRO) {
              uint8_t step_count = 0;
              if (record_len < 2) {
                  break;
              }
              step_count = record[1];
              if (step_count == 0 || step_count > MAX_VOICE_MACRO_STEP ||
                  (uint16_t)(2 + (uint16_t)step_count * 2) != record_len) {
                  break;
              }
          } else if (record[0] == VOICE_ACTION_TYPE_MEDIA) {
              uint32_t code;
              if (record_len != 5) {
                  break;
              }
              code = (uint32_t)record[1] |
                     ((uint32_t)record[2] << 8) |
                     ((uint32_t)record[3] << 16) |
                     ((uint32_t)record[4] << 24);
              if (code == 0) {
                  break;
              }
          } else if (record[0] == VOICE_ACTION_TYPE_DEFAULT) {
              if (record_len != 1) {
                  break;
              }
          } else {
              break;
          }

          dm_save_voice_action(index, record, record_len);
          break;
      }

      case CMD_VOICE_ACTION_CHUNK: {
          uint8_t index = 0;
          uint16_t total = 0;
          uint16_t offset = 0;
          uint8_t chunk_len = 0;
          const uint8_t *chunk = NULL;
          int nlu_total = uni_nlu_get_content_count();

          if (msg->data_len < 6 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          total = (uint16_t)msg->payload[1] |
                  ((uint16_t)msg->payload[2] << 8);
          offset = (uint16_t)msg->payload[3] |
                   ((uint16_t)msg->payload[4] << 8);
          chunk_len = msg->payload[5];
          if (index >= nlu_total || s_nlu_is_system_cmd(index) ||
              total == 0 || total > VOICE_ACTION_RECORD_MAX ||
              chunk_len == 0 || chunk_len > VOICE_ACTION_CHUNK_MAX ||
              (uint16_t)(6 + chunk_len) > msg->data_len ||
              offset >= total ||
              (uint16_t)(offset + chunk_len) > total) {
              break;
          }
          chunk = &msg->payload[6];

          if (offset == 0) {
              s_va_upload_index = index;
              s_va_upload_total = total;
              s_va_upload_received = 0;
              s_va_upload_active = true;
          }
          if (!s_va_upload_active ||
              index != s_va_upload_index ||
              total != s_va_upload_total ||
              offset != s_va_upload_received) {
              break;
          }

          memcpy(&s_va_upload[offset], chunk, chunk_len);
          s_va_upload_received += chunk_len;
          if (s_va_upload_received == s_va_upload_total) {
              if (s_voice_action_record_valid(s_va_upload, s_va_upload_total)) {
                  dm_save_voice_action(s_va_upload_index, s_va_upload,
                                       (uint8_t)s_va_upload_total);
              }
              s_va_upload_active = false;
          }
          break;
      }

      case CMD_GET_VOICE_MODE_COUNT: {
          uint8_t count = s_voice_mode_count;
          send_frame(CMD_VOICE_MODE_COUNT_DATA, &count, 1);
          break;
      }

      case CMD_GET_VOICE_MODE: {
          uint8_t index = 0;
          uint8_t trigger = 0xFF;
          uint8_t mask[VOICE_MODE_MASK_BYTES] = {0};
          uint8_t data[3 + VOICE_MODE_MASK_BYTES];

          if (msg->data_len < 1 || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          if (index >= s_voice_mode_count) {
              break;
          }
          s_voice_mode_read(index, &trigger, mask);
          data[0] = index;
          data[1] = s_voice_mode_count;
          data[2] = trigger;
          memcpy(&data[3], mask, VOICE_MODE_MASK_BYTES);
          send_frame(CMD_VOICE_MODE_DATA, data, sizeof(data));
          break;
      }

      case CMD_SET_VOICE_MODE_COUNT: {
          uint8_t count = 0;
          if (msg->data_len < 1 || msg->payload == NULL) {
              break;
          }
          count = msg->payload[0];
          if (count > VOICE_MODE_MAX) {
              break;
          }
          dm_save_voice_mode_count(count);
          s_voice_mode_count = count;
          s_active_voice_mode = 0;
          s_voice_mode_send_active();
          break;
      }

      case CMD_SET_VOICE_MODE: {
          uint8_t index = 0;
          uint8_t trigger = 0xFF;
          const uint8_t *mask = NULL;
          int total = uni_nlu_get_content_count();

          if (msg->data_len < 2 + VOICE_MODE_MASK_BYTES || msg->payload == NULL) {
              break;
          }
          index = msg->payload[0];
          trigger = msg->payload[1];
          if (index >= s_voice_mode_count || index >= VOICE_MODE_MAX) {
              break;
          }
          if (trigger >= total) {
              break;
          }
          if (s_nlu_is_system_cmd(trigger)) {
              break;
          }
          mask = &msg->payload[2];
          dm_save_voice_mode(index, trigger, mask);
          break;
      }

      case CMD_GET_ACTIVE_VOICE_MODE:
          s_voice_mode_send_active();
          break;

      case CMD_CONFIG_SUCCESS: {
          char text[64] = {0};
          strcpy(text, "配置成功");
          xQueueSend(*ui_get_cmd_word_queue(), text, 0);
          ui_notify();
          break;
      }

      default:
          LOGT(TAG, "unknown cmd 0x%02x\n", msg->cmd_type);
          break;
    }
}
