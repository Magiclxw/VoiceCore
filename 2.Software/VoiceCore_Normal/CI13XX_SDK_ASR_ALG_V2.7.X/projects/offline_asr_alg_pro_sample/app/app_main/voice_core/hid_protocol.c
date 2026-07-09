#include "hid_protocol.h"
#include "user_ch9329.h"
#include "data_manager.h"
#include "ci_log.h"

QueueHandle_t xCmdQueue = NULL;
static bool parse_frame(const uint8_t *frame, int frame_len, parsed_cmd_t *cmd);
void rec_data_handler(const uint8_t *frame, int frame_len) {
    mprintf("rec_data_handler\n");

    parsed_cmd_t cmd;
    if (parse_frame(frame, frame_len, &cmd)) {
        // 向队列发送，不等待（中断不能阻塞）
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(xCmdQueue, &cmd, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

void init_hid_protocol()
{
    xCmdQueue = xQueueCreate(16, sizeof(parsed_cmd_t));
    ch9329_register_data_handler(rec_data_handler);
}

void send_frame(uint8_t cmd_type, uint8_t* data, uint8_t data_len) {
    uint8_t* frame;
    frame = malloc(data_len + 2);
    if (frame == NULL) return;
    frame[0] = cmd_type;
    frame[1] = data_len;
    memcpy(&frame[2], data, data_len);

    ch9329_send_my_hid_data(frame, data_len + 2);

    free(frame);
}

static bool parse_frame(const uint8_t *frame, int frame_len, parsed_cmd_t *cmd) {
    // 校验长度等
    cmd->cmd_type = frame[0];
    mprintf("parse_frame cmd_type %d\n", cmd->cmd_type);
    switch (cmd->cmd_type) {
        case CMD_TYPE_GET_VERSION: 
        {
            break;
        }
        case CMD_TYPE_SET_MODE:
        {
            cmd->params.set_mode.working_mode = frame[2];
            cmd->params.set_mode.auto_click_id = frame[3];  // 下层直接接收，上层根据模式决定使用哪些数据
            cmd->params.set_mode.enveriment = frame[3] | (frame[4]<<8) | (frame[5]<<16) | (frame[6]<<24);
            mprintf("parse_frame set_mode working_mode %d working_env %d auto_click_id %d\n", cmd->params.set_mode.working_mode, cmd->params.set_mode.enveriment, cmd->params.set_mode.auto_click_id);
            break;
        }
        case CMD_TYPE_GET_STATUS:
        {
            break;
        }
        case CMD_TYPE_SET_AUTOCLICK:
        {
            // cmd->params.set_autoclick.index = frame[2];
            // cmd->params.set_autoclick.type = frame[3];
            // cmd->params.set_autoclick.count = frame[4];
            // cmd->params.set_autoclick.interval_10ms = frame[5];
            // cmd->params.set_autoclick.button = frame[6];
            memcpy(cmd->params.set_autoclick.data, &frame[2], 10);
            break;
        }
        case CMD_TYPE_SET_COMBO:
        {
            cmd->params.set_combo.index = frame[2];
            cmd->params.set_combo.modifier = frame[3];
            memcpy(cmd->params.set_combo.keycode, &frame[4], 6);
            break;
        }
        case CMD_TYPE_SET_MACRO:
        {
            cmd->params.set_macro.index = frame[2];
            cmd->params.set_macro.step_count = frame[3];
            memcpy(cmd->params.set_macro.macro_data, &frame[4], cmd->params.set_macro.step_count * 2);
            break;
        }
        case CMD_GET_COMBO_CONFIG:
        case CMD_GET_MACRO_CONFIG:
        case CMD_GET_AUTOCLICK_CONFIG:
        {
            cmd->params.get_config.index = frame[2];
            break;
        }
        case CMD_TYPE_GET_WAKEUP_TIME:
        {
            break;
        }
        case CMD_TYPE_SET_WAKEUP_TIME:
        {
            cmd->params.set_wakeup_time.wakeup_time = frame[2] | (frame[3]<<8) | (frame[4]<<16) | (frame[5]<<24);
            break;
        }
        case CMD_TYPE_SET_PC_PASSWORD:
        {
            cmd->params.set_password.length = frame[2];
            memcpy(cmd->params.set_password.password, &frame[3], cmd->params.set_password.length);
            break;
        }
        default: return false;
    }
    return true;
}