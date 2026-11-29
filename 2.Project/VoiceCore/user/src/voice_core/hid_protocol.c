#include "hid_protocol.h"
#include "user_ch9329.h"
#include "data_manager.h"
#include "uni_log.h"

#define TAG "hid_proto"

QueueHandle_t g_host_cmd_queue = NULL;

static uint8_t  s_cmd_pool[HID_CMD_POOL_BLOCK_NUM][HID_CMD_POOL_BLOCK_SIZE];
static uint32_t s_cmd_pool_bitmap = 0;   /* bit=1 表示已占用；支持 32 块 */

// static bool parse_frame(const uint8_t *frame, int frame_len, parsed_cmd_t *cmd);

/* 仅清位图，不关中断；供 ISR 内部直接调用 */
static inline void pool_free_block(uint8_t *ptr)
{
    if (ptr == NULL) return;
    if (ptr < &s_cmd_pool[0][0] || ptr >= &s_cmd_pool[HID_CMD_POOL_BLOCK_NUM][0]) {
        return;
    }
    int idx = (int)((ptr - &s_cmd_pool[0][0]) / HID_CMD_POOL_BLOCK_SIZE);
    if (idx >= 0 && idx < HID_CMD_POOL_BLOCK_NUM) {
        s_cmd_pool_bitmap &= ~(1u << idx);
    }
}

/* 从 ISR 或任务中分配一块（不关中断；与任务侧 release 的临界区配合即安全） */
static inline uint8_t *pool_alloc(void)
{
    int i;
    for (i = 0; i < HID_CMD_POOL_BLOCK_NUM; i++) {
        if (!(s_cmd_pool_bitmap & (1u << i))) {
            s_cmd_pool_bitmap |= (1u << i);
            return s_cmd_pool[i];
        }
    }
    return NULL;
}

/* 任务侧释放：关中断，避免与 ISR 中的 pool_alloc 交错 */
void hid_cmd_release(hid_cmd_msg_t *msg)
{
    if (msg == NULL || msg->payload == NULL) return;
    taskENTER_CRITICAL();
    pool_free_block(msg->payload);
    taskEXIT_CRITICAL();
    msg->payload = NULL;
}

void rec_data_handler(const uint8_t *frame, int frame_len) {
    // LOGT(TAG, "rec_data_handler\n");

    // parsed_cmd_t cmd;
    // if (parse_frame(frame, frame_len, &cmd)) {
    //     BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    //     xQueueSendFromISR(g_host_cmd_queue, &cmd, &xHigherPriorityTaskWoken);
    //     portYIELD_FROM_ISR();
    // }
    if (frame == NULL || frame_len < 2) return;   /* 至少 cmd_type + data_len */

    uint8_t cmd_type = frame[0];
    uint8_t data_len = frame[1];

    /* 校验长度一致性，容忍截断 */
    if ((int)data_len + 2 > frame_len) {
        LOGT(TAG, "truncated frame cmd=0x%02x len=%u/%d, drop\n",
             cmd_type, data_len, frame_len);
        return;
    }
    if (data_len > HID_CMD_POOL_BLOCK_SIZE) {
        LOGT(TAG, "payload %u > pool block %d, drop cmd=0x%02x\n",
             data_len, HID_CMD_POOL_BLOCK_SIZE, cmd_type);
        return;
    }

    hid_cmd_msg_t msg;
    msg.cmd_type = cmd_type;
    msg.data_len = data_len;
    msg.payload  = NULL;

    if (data_len > 0) {
        msg.payload = pool_alloc();
        if (msg.payload == NULL) {
            LOGT(TAG, "cmd pool exhausted, drop cmd=0x%02x\n", cmd_type);
            return;
        }
        memcpy(msg.payload, &frame[2], data_len);
    }

    BaseType_t woken = pdFALSE;
    if (xQueueSendFromISR(g_host_cmd_queue, &msg, &woken) != pdTRUE) {
        /* 队列满：ISR 内直接归还池块（ISR 上下文独占位图，无需临界区） */
        pool_free_block(msg.payload);
        LOGT(TAG, "cmd queue full, drop cmd=0x%02x\n", cmd_type);
    }
    portYIELD_FROM_ISR();
}

void init_hid_protocol(void) {
    s_cmd_pool_bitmap = 0;
    g_host_cmd_queue = xQueueCreate(5, sizeof(hid_cmd_msg_t));
    ch9329_register_data_handler(rec_data_handler);
}

void send_frame(uint8_t cmd_type, uint8_t* data, uint8_t data_len) {
    uint8_t* frame = malloc(data_len + 2);
    if (frame == NULL) return;

    frame[0] = cmd_type;
    frame[1] = data_len;
    memcpy(&frame[2], data, data_len);

    ch9329_send_my_hid_data(frame, data_len + 2);

    free(frame);
}

// static bool parse_frame(const uint8_t *frame, int frame_len, parsed_cmd_t *cmd) {
//     cmd->cmd_type = frame[0];
//     switch (cmd->cmd_type) {
//         case CMD_TYPE_GET_VERSION: 
//         {
//             break;
//         }
//         case CMD_TYPE_SET_MODE:
//         {
//             cmd->params.set_mode.working_mode = frame[2];
//             cmd->params.set_mode.auto_click_id = frame[3];  // 下层直接接收，上层根据模式决定使用哪些数据
//             cmd->params.set_mode.working_env = frame[3] | (frame[4]<<8) | (frame[5]<<16) | (frame[6]<<24);
//             cmd->params.set_mode.gaming_env = frame[7] | (frame[8]<<8) | (frame[9]<<16) | (frame[10]<<24);
//             break;
//         }
//         case CMD_TYPE_GET_STATUS:
//         {
//             break;
//         }
//         case CMD_TYPE_SET_AUTOCLICK:
//         {
//             // cmd->params.set_autoclick.index = frame[2];
//             // cmd->params.set_autoclick.type = frame[3];
//             // cmd->params.set_autoclick.count = frame[4];
//             // cmd->params.set_autoclick.interval_10ms = frame[5];
//             // cmd->params.set_autoclick.button = frame[6];
//             memcpy(cmd->params.set_autoclick.data, &frame[2], 10);
//             break;
//         }
//         case CMD_TYPE_SET_COMBO:
//         {
//             cmd->params.set_combo.index = frame[2];
//             cmd->params.set_combo.modifier = frame[3];
//             memcpy(cmd->params.set_combo.keycode, &frame[4], 6);
//             break;
//         }
//         case CMD_TYPE_SET_MACRO:
//         {
//             cmd->params.set_macro.index = frame[2];
//             cmd->params.set_macro.step_count = frame[3];
//             memcpy(cmd->params.set_macro.macro_data, &frame[4], cmd->params.set_macro.step_count * 2);
//             break;
//         }
//         case CMD_GET_COMBO_CONFIG:
//         case CMD_GET_MACRO_CONFIG:
//         case CMD_GET_AUTOCLICK_CONFIG:
//         {
//             cmd->params.get_config.index = frame[2];
//             break;
//         }
//         case CMD_TYPE_GET_WAKEUP_TIME:
//         {
//             break;
//         }
//         case CMD_TYPE_SET_WAKEUP_TIME:
//         {
//             cmd->params.set_wakeup_time.wakeup_time = frame[2] | (frame[3]<<8) | (frame[4]<<16) | (frame[5]<<24);
//             break;
//         }
//         default: return false;
//     }
//     return true;
// }

bool hid_get_set_mode(const hid_cmd_msg_t *msg,
                      uint8_t  *working_mode,
                      uint8_t  *auto_click_id,
                      uint32_t *working_env,
                      uint32_t *gaming_env)
{
    if (working_mode)  *working_mode  = 0;
    if (auto_click_id) *auto_click_id = 0;
    if (working_env)   *working_env   = 0;
    if (gaming_env)    *gaming_env    = 0;

    /* payload[0]=working_mode
     * payload[1]=auto_click_id（与 working_env 低字节复用，按协议语义取用）
     * payload[1..4]=working_env (LE)
     * payload[5..8]=gaming_env  (LE)
     */
    if (msg == NULL || msg->payload == NULL || msg->data_len < 9) return false;
    const uint8_t *p = msg->payload;

    if (working_mode)  *working_mode  = p[0];
    if (auto_click_id) *auto_click_id = p[1];
    if (working_env)   *working_env   = (uint32_t)p[1]
                                      | ((uint32_t)p[2] << 8)
                                      | ((uint32_t)p[3] << 16)
                                      | ((uint32_t)p[4] << 24);
    if (gaming_env)    *gaming_env    = (uint32_t)p[5]
                                      | ((uint32_t)p[6] << 8)
                                      | ((uint32_t)p[7] << 16)
                                      | ((uint32_t)p[8] << 24);
    return true;
}

bool hid_get_set_combo(const hid_cmd_msg_t *msg,
                       uint8_t *index,
                       uint8_t *modifier,
                       uint8_t  keycode[6])
{
    if (index)    *index    = 0;
    if (modifier) *modifier = 0;
    if (keycode)  memset(keycode, 0, 6);

    /* payload[0]=index, payload[1]=modifier, payload[2..7]=keycode[6] */
    if (msg == NULL || msg->payload == NULL || msg->data_len < 8) return false;
    const uint8_t *p = msg->payload;

    if (index)    *index    = p[0];
    if (modifier) *modifier = p[1];
    if (keycode)  memcpy(keycode, &p[2], 6);
    return true;
}

bool hid_get_set_macro(const hid_cmd_msg_t *msg,
                       uint8_t        *index,
                       uint8_t        *step_count,
                       const uint8_t **macro_data)
{
    if (index)      *index      = 0;
    if (step_count) *step_count = 0;
    if (macro_data) *macro_data = NULL;

    /* payload[0]=index, payload[1]=step_count,
     * payload[2..]=step_count * 2 字节的宏步骤 */
    if (msg == NULL || msg->payload == NULL || msg->data_len < 2) return false;
    const uint8_t *p     = msg->payload;
    uint8_t        steps = p[1];
    uint32_t       need  = 2u + (uint32_t)steps * 2u;
    if (need > msg->data_len) return false;

    if (index)      *index      = p[0];
    if (step_count) *step_count = steps;
    if (macro_data) *macro_data = &p[2];   /* 零拷贝，指向池块 */
    return true;
}

bool hid_get_set_autoclick(const hid_cmd_msg_t *msg, uint8_t data[10])
{
    if (data) memset(data, 0, 10);
    if (msg == NULL || msg->payload == NULL || msg->data_len < 10) return false;
    if (data) memcpy(data, msg->payload, 10);
    return true;
}

bool hid_get_config(const hid_cmd_msg_t *msg, uint8_t *index)
{
    if (index) *index = 0;
    if (msg == NULL || msg->payload == NULL || msg->data_len < 1) return false;
    if (index) *index = msg->payload[0];
    return true;
}

bool hid_get_set_wakeup_time(const hid_cmd_msg_t *msg, uint32_t *wakeup_time)
{
    if (wakeup_time) *wakeup_time = 0;
    if (msg == NULL || msg->payload == NULL || msg->data_len < 4) return false;
    const uint8_t *p = msg->payload;
    if (wakeup_time) *wakeup_time = (uint32_t)p[0]
                                  | ((uint32_t)p[1] << 8)
                                  | ((uint32_t)p[2] << 16)
                                  | ((uint32_t)p[3] << 24);
    return true;
}

bool hid_get_clock(const hid_cmd_msg_t *msg, uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour, uint8_t *minute, uint8_t *second) {
    if (msg == NULL || msg->payload == NULL || msg->data_len < 4) return false;
    const uint8_t *p = msg->payload;
    *year = p[0] | (p[1] << 8);
    *month = p[2];
    *day = p[3];
    *hour = p[4];
    *minute = p[5];
    *second = p[6];
    return true;
}