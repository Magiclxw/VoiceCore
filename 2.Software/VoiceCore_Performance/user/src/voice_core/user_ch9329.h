#ifndef USER_CH9329_H__
#define USER_CH9329_H__

#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"
#include "user_gpio.h"
#include "hid.h"

#define CH9329_RST_PIN  GPIO_NUM_B2

#define FRAME_HEAD_H    (0x57)
#define FRAME_HEAD_L    (0xAB)
#define FRAME_ADDR      (0x00)
#define RX_BUFFER_SIZE  128   // 鎺ユ敹缂撳啿鍖哄ぇ灏?
#define FRAME_CMD_GET_INFO              (0x01)
#define FRAME_CMD_SEND_KB_GENERAL_DATA  (0x02)
#define FRAME_CMD_SEND_MEDIA_DATA       (0x03)
#define FRAME_CMD_SEND_MS_ABS_DATA      (0x04)
#define FRAME_CMD_SEND_MS_REL_DATA      (0x05)
#define FRAME_CMD_SEND_MY_HID_DATA      (0x06)
#define FRAME_CMD_READ_MY_HID_DATA      (0x87)
#define FRAME_CMD_GET_PARA_CFG          (0x08)
#define FRAME_CMD_SET_PARA_CFG          (0x09)
#define FRAME_CMD_GET_USB_STRING        (0x0A)
#define FRAME_CMD_SET_USB_STRING        (0x0B)
#define FRAME_CMD_SET_DEFAULT_CFG       (0x0C)
#define FRAME_CMD_RESET                 (0x0F)

#define MEDIA_KEY_CODE_ACPI_RELEASE     (0x0100)
#define MEDIA_KEY_CODE_ACPI_POWER       (0x0101)
#define MEDIA_KEY_CODE_ACPI_SLEEP       (0x0102)
#define MEDIA_KEY_CODE_ACPI_WAKEUP      (0x0104)

#define MEDIA_KEY_CODE_RELEASE          (0x02000000)
#define MEDIA_KEY_CODE_VOLUME_UP        (0x02010000)
#define MEDIA_KEY_CODE_VOLUME_DOWN      (0x02020000)
#define MEDIA_KEY_CODE_MUTE             (0x02040000)
#define MEDIA_KEY_CODE_PLAY_PAUSE       (0x02080000)
#define MEDIA_KEY_CODE_NEXT_TRACK       (0x02100000)
#define MEDIA_KEY_CODE_PREV_TRACK       (0x02200000)
#define MEDIA_KEY_CODE_CD_STOP          (0x02400000)
#define MEDIA_KEY_CODE_EJECT            (0x02800000)
#define MEDIA_KEY_CODE_EMAIL            (0x02000100)
#define MEDIA_KEY_CODE_SEARCH           (0x02000200)
#define MEDIA_KEY_CODE_FAVORITES        (0x02000400)
#define MEDIA_KEY_CODE_HOME             (0x02000800)
#define MEDIA_KEY_CODE_BACK             (0x02001000)
#define MEDIA_KEY_CODE_FORWARD          (0x02002000)
#define MEDIA_KEY_CODE_STOP             (0x02004000)
#define MEDIA_KEY_CODE_REFRESH          (0x02008000)
#define MEDIA_KEY_CODE_MEDIA            (0x02000001)
#define MEDIA_KEY_CODE_EXPLORER         (0x02000002)
#define MEDIA_KEY_CODE_CALCULATOR       (0x02000004)
#define MEDIA_KEY_CODE_SCREEN_SAVE      (0x02000008)
#define MEDIA_KEY_CODE_COMPUTER         (0x02000010)
#define MEDIA_KEY_CODE_MINIMIZE         (0x02000020)
#define MEDIA_KEY_CODE_RECORD           (0x02000040)
#define MEDIA_KEY_CODE_REWIND           (0x02000080)

typedef enum {
    RX_STATE_IDLE,
    RX_STATE_GOT_HEAD1,
    RX_STATE_GOT_HEAD2,
    RX_STATE_ADDR,
    RX_STATE_CMD,
    RX_STATE_DATA,
    RX_STATE_CHECK
} rx_state_t;

typedef enum chip_working_mode {
    kSoftwareWorkingMode0 = 0x00,
    kSoftwareWorkingMode1 = 0x01,
    kSoftwareWorkingMode2 = 0x02,
    kSoftwareWorkingMode3 = 0x03,
    kHardwareWorkingMode0 = 0x80,
    kHardwareWorkingMode1 = 0x81,
    kHardwareWorkingMode2 = 0x82,
    kHardwareWorkingMode3 = 0x83,
}chip_working_mode_e;

typedef enum chip_trans_mode {
    kSoftwareTransMode0 = 0x00,
    kSoftwareTransMode1 = 0x01,
    kSoftwareTransMode2 = 0x01,
    kHardwareTransMode0 = 0x00,
    kHardwareTransMode1 = 0x01,
    kHardwareTransMode2 = 0x02,
}chip_trans_mode_e;

typedef struct chip_config {
    chip_working_mode_e working_mode;
    chip_trans_mode_e trans_mode;
    uint8_t uart_addr;
    uint32_t uart_baud;
    uint16_t reserved1;
    uint16_t uart_pack_interval;
    uint16_t vid;
    uint16_t pid;
    uint16_t usb_interval;
    uint16_t usb_up_delay;
    uint8_t usb_auto_enter;
    uint8_t usb_enter_simble[8];
    uint8_t usb_filter_string[8];
    uint8_t usb_string_enable;
    uint8_t usb_quick_upload;
    uint8_t reserved2[12];
}chip_conifg_t;

typedef void (*hid_data_callback_t)(const uint8_t *frame, int frame_len);

void init_ch9329(void);
void reset_ch9329();
void ch9329_send_kb_data(hid_keyboard_modifier_bm_t modifier, uint8_t keycode[6]);
void ch9329_send_kb_media_acpi_data(uint16_t media);
void ch9329_send_kb_media_data(uint32_t media);
void ch9329_send_mouse_abs_data(uint8_t button, uint16_t x_coord, uint16_t y_coord, int8_t scroll);
void ch9329_send_mouse_rel_data(uint8_t button, uint8_t x_offset, uint8_t y_offset, int8_t scroll);
void ch9329_send_my_hid_data(uint8_t* data, uint8_t length);
void ch9329_read_my_hid_data(uint8_t* rec_data, uint8_t* resolve_data);
void uart_rx_byte_handler(uint8_t byte);

void ch9329_register_data_handler(hid_data_callback_t cb);

#endif
