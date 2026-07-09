#include "voice_core.h"
#include "user_ch9329.h"
#include "user_config.h"
#include "user_event.h"
#include "user_gpio.h"
#include "user_player.h"
#include "user_uart.h"
#include "user_led.h"
#include "analog_device.h"

#define TAG "VOICE_CORE"


uint32_t current_working_environment = 0;
uint32_t current_gaming_environment = GAMING_ENV_NONE;

static char s_cmd_data[15] = {0};

static QueueHandle_t s_custom_setting_queue = NULL;

static bool update_mode(const char* cmd);
static void cs_handle_task(void *args);
static void cmd_handle_task(void *args);


static void _audio_play_start_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_audio_play_t *play_event = NULL;
  // set_led_state(kDeviceStateActive);
}

static void _audio_play_end_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_audio_end_t *end_event = NULL;
  set_led_state(kDeviceStateWorking);
}

static void _goto_sleeping_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_goto_sleeping_t *sleeping_event = NULL;
  set_led_state(kDeviceStateSleeping);
}

static void _goto_awakened_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_goto_awakend_t *awakened_event = NULL;
  set_led_state(kDeviceStateWorking);
}

static void _custom_setting_cb(USER_EVENT_TYPE event,
                               user_event_context_t *context) {
  event_custom_setting_t *setting = NULL;
  if (context) {
    setting = &context->custom_setting;
    LOGT(TAG, "user command: %s", setting->cmd);
    char cmd_data[16] = {0};
    strcpy(cmd_data, setting->cmd);
    // set_led_state(kDeviceStateActive);
    // update_mode(setting->cmd);
    // user_player_reply_list_random(setting->reply_files);
    // uni_msleep(300);
    // set_led_state(kDeviceStateWorking);
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(s_custom_setting_queue, cmd_data, &xHigherPriorityTaskWoken);

    user_player_reply_list_random(setting->reply_files);
  }
}

static void _register_event_callback(void) {
  user_event_subscribe_event(USER_AUDIO_PLAY_START, _audio_play_start_cb);
  user_event_subscribe_event(USER_AUDIO_PLAY_END, _audio_play_end_cb);
  user_event_subscribe_event(USER_CUSTOM_SETTING, _custom_setting_cb);
  user_event_subscribe_event(USER_GOTO_SLEEPING, _goto_sleeping_cb);
  user_event_subscribe_event(USER_GOTO_AWAKENED, _goto_awakened_cb);
}

static void create_cs_handle_task() {
  uni_pthread_t pid;
  thread_param param;
  param.stack_size = STACK_SMALL_SIZE;
  param.priority   = OS_PRIORITY_HIGH;
  strncpy(param.task_name, "cs_handle_task", sizeof(param.task_name) - 1);
  uni_pthread_create(&pid, &param, cs_handle_task, NULL);
}

static void create_cmd_handle_task() {
  uni_pthread_t pid;
  thread_param param;
  param.stack_size = STACK_NORMAL_SIZE;
  param.priority   = OS_PRIORITY_NORMAL;
  strncpy(param.task_name, "cmd_handle_task", sizeof(param.task_name) - 1);
  uni_pthread_create(&pid, &param, cmd_handle_task, NULL);
}

static void cs_handle_task(void *args) {
  char cmd_data[16] = {0};
  while (1) {
    if (xQueueReceive(s_custom_setting_queue, cmd_data, portMAX_DELAY) == pdTRUE) {

      set_led_state(kDeviceStateActive);
      update_mode(cmd_data);
      uni_msleep(100);
      set_led_state(kDeviceStateWorking);
    }
  }
}

static void cmd_handle_task(void *args) {
  parsed_cmd_t cmd;
  while(1){
    if (xQueueReceive(xCmdQueue, &cmd, portMAX_DELAY)) {
      handle_parsed_cmd(&cmd);
    }
  }
}

int voice_core_init(void) {
  user_gpio_init();
  init_device();
  init_ch9329();
  init_led();
  reset_ch9329();
  init_hid_protocol();
  init_data_manager();
  
  

  dm_read_gaming_env(&current_gaming_environment);

  s_custom_setting_queue = xQueueCreate(1, 16);

  create_cs_handle_task();
  create_cmd_handle_task();

  _register_event_callback();
  set_led_state(kDeviceStateSleeping);

  user_player_shutup_mode();
  return 0;
}

static bool update_mode(const char *cmd) {
  bool ret = false;
  if (0 == uni_strcmp(cmd, CMD_ENTER_DELTA_FORCE)) {
    current_gaming_environment = GAMING_ENV_DELTA_FORCE;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_EXIT_DELTA_FORCE)) {
    current_gaming_environment = GAMING_ENV_NONE;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_ENTER_PUBG)) {
    current_gaming_environment = GAMING_ENV_PUBG;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_EXIT_PUBG)) {
    current_gaming_environment = GAMING_ENV_NONE;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_ENTER_OVERWATCH)) {
    current_gaming_environment = GAMING_ENV_OVERWATCH;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_EXIT_OVERWATHC)) {
    current_gaming_environment = GAMING_ENV_NONE;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_ENTER_ABREAKOUT)) {
    current_gaming_environment = GAMING_ENV_ARENA_BREAKOUT;
    ret = true;
  } else if (0 == uni_strcmp(cmd, CMD_EXIT_ABREAKOUT)) {
    current_gaming_environment = GAMING_ENV_NONE;
    ret = true;
  } 
  
  if (ret == true) {
    dm_save_gaming_env(current_gaming_environment);
  } else {
    if (current_gaming_environment & GAMING_ENV_DELTA_FORCE) {
      if (exec_delta_force_cmd(cmd)) {
        return;
      }
    }
    if (current_gaming_environment & GAMING_ENV_PUBG) {
      if (exec_pubg_cmd(cmd)) {
        return;
      }
    }
    if (current_gaming_environment & GAMING_ENV_OVERWATCH) {
      if (exec_overwatch_cmd(cmd)) {
        return;
      }
    }
    if (current_gaming_environment & GAMING_ENV_ARENA_BREAKOUT) {
      if (exec_arena_breakout_cmd(cmd)) {
        return;
      }
    }
    set_led_state(kDeviceStateError);
    LOGT(TAG, "Unconcerned command: %s", cmd);
    }
}

void handle_parsed_cmd(const parsed_cmd_t *cmd) {
    LOGT(TAG, "voice core received cmd: %d\n", cmd->cmd_type);
    switch (cmd->cmd_type) {
      case CMD_TYPE_GET_VERSION: {
        uint8_t data[5] = {VOICE_CORE_TYPE, VOICE_CORE_VERSION_1, VOICE_CORE_VERSION_2, VOICE_CORE_VERSION_3, VOICE_CORE_VERSION_4};
        send_frame(CMD_TYPE_VERSION_DATA, data, 5);
        break;
      }
      case CMD_TYPE_GET_STATUS: {
          uint8_t working_mode = 0;
          uint32_t working_env = current_gaming_environment;
          uint32_t gaming_env = current_gaming_environment;
          uint8_t data[9] = {working_mode, working_env & 0xFF, (working_env >> 8) & 0xFF, (working_env >> 16) & 0xFF, (working_env >> 24) & 0xFF, \
          gaming_env & 0xFF, (gaming_env >> 8) & 0xFF, (gaming_env >> 16) & 0xFF, (gaming_env >> 24) & 0xFF};
          send_frame(CMD_TYPE_STATUS_DATA, data, 9);
          break;
      }
      case CMD_TYPE_SET_MODE: {
          uint8_t working_mode = cmd->params.set_mode.working_mode;
          uint32_t working_env = cmd->params.set_mode.working_env;
          uint32_t gaming_env = cmd->params.set_mode.gaming_env;
          if (working_mode == kWorkingModeNormal) {
            // 发送响应
            uint8_t data[9] = {working_mode, working_env & 0xFF, (working_env >> 8) & 0xFF, (working_env >> 16) & 0xFF, (working_env >> 24) & 0xFF, \
            gaming_env & 0xFF, (gaming_env >> 8) & 0xFF, (gaming_env >> 16) & 0xFF, (gaming_env >> 24) & 0xFF};
            send_frame(CMD_TYPE_STATUS_DATA, data, 9);
          }
          break;
      }
      case CMD_TYPE_SET_AUTOCLICK: {

        break;
      }
      case CMD_TYPE_SET_COMBO:
      {
        break;
      }
      case CMD_TYPE_SET_MACRO:
      {
        break;
      }
      case CMD_GET_COMBO_CONFIG: {
        break;
      }
      case CMD_GET_MACRO_CONFIG: {
        break;
      }
      case CMD_GET_AUTOCLICK_CONFIG: {
        break;
      }
      case CMD_TYPE_SET_WAKEUP_TIME: { 
        // uint32_t wakeup_time = cmd->params.set_wakeup_time.wakeup_time;
        // dm_save_enter_sleep_time(wakeup_time);
        // s_enter_wakeup_time = wakeup_time;
        break;
      }
      case CMD_TYPE_GET_WAKEUP_TIME: {
        uint32_t wakeup_time = 3600;
        uint8_t data[4] = {wakeup_time & 0xFF, (wakeup_time >> 8) & 0xFF, (wakeup_time >> 16) & 0xFF, (wakeup_time >> 24) & 0xFF};
        send_frame(CMD_TYPE_WAKEUP_TIME_DATA, data, 4);
        break;
      }
    }
}
