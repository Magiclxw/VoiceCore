#ifndef _HID_PROTOCOL_H_
#define _HID_PROTOCOL_H_ 

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "data_manager.h"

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
#define CMD_TYPE_SET_PC_PASSWORD    (0x18)

#define FRAME_SUPPORTED_ITEMS   (25)


// 命令参数 union
typedef struct {
    uint8_t cmd_type;                // 命令类型
    union {
        // 无参数的命令（如 GET_STATUS, GET_CONFIG）
        struct {} empty;
        // CMD_TYPE_SET_MODE
        struct {
            uint8_t working_mode;
            uint32_t enveriment;
            uint8_t auto_click_id;
        } set_mode;
        // CMD_TYPE_SET_MACRO（示例，根据实际补充）
        struct {
            uint8_t index;
            uint8_t step_count;
            macro_data_t macro_data[MAX_MACRO_STEP];
        } set_macro;
        // CMD_TYPE_SET_COMBO
        struct {
            uint8_t index;
            uint8_t modifier;
            uint8_t keycode[6];
        } set_combo;
        // CMD_TYPE_SET_AUTOCLICK
        struct {
            uint8_t data[10];
        } set_autoclick;
        struct {
            uint8_t index;
        } get_config;
        struct {
            uint32_t wakeup_time;
        } set_wakeup_time;
        struct {
            uint8_t length;
            char password[30];
        } set_password;
    } params;
} parsed_cmd_t;

extern QueueHandle_t xCmdQueue;

void init_hid_protocol();
void send_frame(uint8_t cmd_type, uint8_t* data, uint8_t data_len);

#endif