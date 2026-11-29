#ifndef _HID_PROTOCOL_H_
#define _HID_PROTOCOL_H_ 

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stdio.h"
#include "stdlib.h"
#include "data_manager.h"

#define HID_CMD_POOL_BLOCK_NUM   8      /* 池块数量，建议 >= 队列深度 + 2 */
#define HID_CMD_POOL_BLOCK_SIZE  64    /* 单条 payload 上限，按最大命令调整 */


#define FRAME_START_H   (0xA5)
#define FRAME_START_L   (0x5A)
#define FRAME_END_H     (0x1F)
#define FRAME_END_L     (0xF1)

#define CMD_TYPE_GET_STATUS         (0x03)
#define CMD_TYPE_STATUS_DATA        (0x04)
#define CMD_TYPE_SET_MODE           (0x05)
#define CMD_TYPE_SET_COMBO          (0x06)
#define CMD_TYPE_SET_MACRO          (0x07)
#define CMD_TYPE_SET_AUTOCLICK      (0x08)
#define CMD_GET_COMBO_CONFIG        (0x09)
#define CMD_COMBO_CONFIG_DATA       (0x0A)
#define CMD_GET_MACRO_CONFIG        (0x0B)
#define CMD_MACRO_CONFIG_DATA       (0x0C)
#define CMD_GET_AUTOCLICK_CONFIG    (0x0D)
#define CMD_AUTOCLICK_CONFIG_DATA   (0x0E)
#define CMD_TYPE_GET_SUPPORTED_TAGS (0x0F)
#define CMD_TYPE_SUPPORTED_TAGS     (0x10)
#define CMD_TYPE_GET_VERSION        (0x11)
#define CMD_TYPE_VERSION_DATA       (0x12)
#define CMD_TYPE_GET_WAKEUP_TIME    (0x15)
#define CMD_TYPE_WAKEUP_TIME_DATA   (0x16)
#define CMD_TYPE_SET_WAKEUP_TIME    (0x17)
#define CMD_SET_PC_PASSWORD         (0x18)
#define CMD_GET_DISPLAY_MODE        (0x1A)
#define CMD_DISPLAY_MODE_DATA       (0x1B)
#define CMD_SET_DISPLAY_MODE        (0x1C)
#define CMD_SET_TIME                (0x1D)
#define CMD_GET_VOICE_COMMAND_COUNT (0x1E)
#define CMD_VOICE_COMMAND_COUNT_DATA (0x1F)
#define CMD_GET_VOICE_COMMAND       (0x20)
#define CMD_VOICE_COMMAND_DATA      (0x21)
#define CMD_GET_VOICE_ACTION        (0x22)
#define CMD_VOICE_ACTION_DATA       (0x23)
#define CMD_SET_VOICE_ACTION        (0x24)
#define CMD_GET_VOICE_MODE_COUNT    (0x25)
#define CMD_VOICE_MODE_COUNT_DATA   (0x26)
#define CMD_GET_VOICE_MODE          (0x27)
#define CMD_VOICE_MODE_DATA         (0x28)
#define CMD_SET_VOICE_MODE          (0x29)
#define CMD_SET_VOICE_MODE_COUNT    (0x2A)
#define CMD_GET_ACTIVE_VOICE_MODE   (0x2B)
#define CMD_ACTIVE_VOICE_MODE_DATA  (0x2C)
#define CMD_CONFIG_SUCCESS          (0x2D)
#define CMD_VOICE_ACTION_CHUNK      (0x2E)
#define CMD_VOICE_ACTION_CHUNK_DATA (0x2F)
#define CMD_GET_VOICE_ACTION_CHUNK  (0x30)

#define CMD_TYPE_PREPARE_UPDATE     (0xF0)  // 准本更新指令


/* 队列消息：小结构 + 指向静态池的 payload（固定 8 字节） */
typedef struct {
    uint8_t  cmd_type;
    uint8_t  data_len;
    uint8_t *payload;   /* 指向静态池块；消费者处理完必须调用 hid_cmd_release */
} hid_cmd_msg_t;



// // 命令参数 union
// typedef struct {
//     uint8_t cmd_type;                // 命令类型
//     union {
//         // 无参数的命令（如 GET_STATUS, GET_CONFIG）
//         struct {} empty;
//         // CMD_TYPE_SET_MODE
//         struct {
//             uint8_t working_mode;
//             uint32_t working_env;
//             uint32_t gaming_env;
//             uint8_t auto_click_id;
//         } set_mode;
//         // CMD_TYPE_SET_MACRO（示例，根据实际补充）
//         struct {
//             uint8_t index;
//             uint8_t step_count;
//             macro_data_t macro_data[MAX_MACRO_STEP];
//         } set_macro;
//         // CMD_TYPE_SET_COMBO
//         struct {
//             uint8_t index;
//             uint8_t modifier;
//             uint8_t keycode[6];
//         } set_combo;
//         // CMD_TYPE_SET_AUTOCLICK
//         struct {
//             uint8_t data[10];
//         } set_autoclick;
//         struct {
//             uint8_t index;
//         } get_config;
//         struct {
//             uint32_t wakeup_time;
//         } set_wakeup_time;
//     } params;
// } parsed_cmd_t;

extern QueueHandle_t g_host_cmd_queue;

/*
 * 协议字节布局只存在于 hid_protocol.c 中；业务层只拿语义变量。
 * 所有 getter：
 *   - msg 为空 / payload 为空 / 长度不足 → 返回 false；
 *   - 返回 false 时输出参数已置零（便于业务层安全使用）；
 *   - 成功返回 true。
 */
bool hid_get_set_mode(const hid_cmd_msg_t *msg,
                      uint8_t  *working_mode,
                      uint8_t  *auto_click_id,
                      uint32_t *working_env,
                      uint32_t *gaming_env);

bool hid_get_set_combo(const hid_cmd_msg_t *msg,
                       uint8_t *index,
                       uint8_t *modifier,
                       uint8_t  keycode[6]);

/* macro_data 为零拷贝指针，指向池块内 payload[2]，每步 2 字节；
 * 调用方需在 hid_cmd_release 之前消费完毕。 */
bool hid_get_set_macro(const hid_cmd_msg_t *msg,
                       uint8_t        *index,
                       uint8_t        *step_count,
                       const uint8_t **macro_data);

bool hid_get_set_autoclick(const hid_cmd_msg_t *msg, uint8_t data[10]);

/* CMD_GET_COMBO_CONFIG / CMD_GET_MACRO_CONFIG / CMD_GET_AUTOCLICK_CONFIG 共用 */
bool hid_get_config(const hid_cmd_msg_t *msg, uint8_t *index);
bool hid_get_set_wakeup_time(const hid_cmd_msg_t *msg, uint32_t *wakeup_time);
bool hid_get_clock(const hid_cmd_msg_t *msg, uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour, uint8_t *minute, uint8_t *second);

void init_hid_protocol(void);
void send_frame(uint8_t cmd_type, uint8_t* data, uint8_t data_len);
void rec_data_handler(const uint8_t *frame, int frame_len);
/* 任务侧：解析 payload -> parsed_cmd_t，成功返回 true */
bool hid_cmd_parse(const hid_cmd_msg_t *msg, hid_cmd_msg_t *out);
/* 任务侧：归还 payload 静态池块（可重复调用，payload=NULL 时安全） */
void hid_cmd_release(hid_cmd_msg_t *msg);

#endif
