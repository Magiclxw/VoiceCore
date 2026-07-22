#include "user_ch9329.h"
#include "user_uart.h"
#include "stdlib.h"
#include "string.h"
#include "uni_log.h"


#define TAG "ch9329"

chip_conifg_t chip_config = {0};
static rx_state_t rx_state = RX_STATE_IDLE;
static uint8_t rx_frame[260];
static int rx_index = 0;
static uint8_t expected_len = 0;
static uint8_t calc_sum = 0;

static uint8_t rx_buffer[RX_BUFFER_SIZE];
static int rx_len = 0;

static void ch9329_get_config(void);
static void process_frame(const uint8_t *frame, int frame_len);
static hid_data_callback_t hid_data_callback = NULL;

static uint8_t calc_checksum(const uint8_t *data, int len) {
    uint8_t sum = 0;
    int i = 0;
    for (i = 0; i < len; i++) {
        sum += data[i];
    }
    return sum;
}

static void reset_rx_state(void) {
    rx_state = RX_STATE_IDLE;
    rx_index = 0;
    expected_len = 0;
    calc_sum = 0;
}

static void uart_send_bytes(char *buffer, int length) {
    user_uart_send(buffer, length);
}

/* callback from user_uart: feed received bytes into state machine byte by byte */
static void _uart_recv_callback(char *buf, int len) {
    memcpy(rx_buffer, buf, len);
    int i;
    LOGT(TAG, "data: ");
    for (i = 0; i < len; i++) {
        LOGT(TAG, "%x ",rx_buffer[i]);
    }
    LOGT(TAG, "\n");

    if (rx_buffer[0] == FRAME_HEAD_H && rx_buffer[1] == FRAME_HEAD_L) {
        uint8_t protocol_len = rx_buffer[4];
        uint8_t recv_checksum = rx_buffer[4 + protocol_len + 1];
        uint8_t cal_checksum = calc_checksum(rx_buffer, protocol_len + 5);
        LOGT(TAG, "rec_checksum: %x, cal_checksum: %x\n", recv_checksum, cal_checksum);
        if (cal_checksum == recv_checksum) {
            // 校验通过，交给上层处理
            LOGT(TAG, "data received");
            process_frame(rx_buffer, protocol_len + 5);
        } else {
            LOGT(TAG, "data error");
            // 校验失败：可记录错误，跳过当前帧头继续搜索
            // （也可以选择保留数据重试，这里简单跳过）
        }
    }
}

static uint8_t ch9329_generate_checksum(uint8_t* cmd) {
    int i;
    uint8_t length = cmd[4];
    uint8_t checksum = 0;
    checksum += FRAME_HEAD_H;
    checksum += FRAME_HEAD_L;
    checksum += FRAME_ADDR;
    for (i = 0; i < length + 2; i++) {
        checksum += cmd[i + 3];
    }
    return checksum;
}

void init_ch9329(void) {
    user_gpio_init();
    user_gpio_set_mode(CH9329_RST_PIN, GPIO_MODE_OUT);
    user_gpio_set_value(CH9329_RST_PIN, 0);

    user_uart_init(_uart_recv_callback);
    ch9329_get_config();
}

void reset_ch9329() {
    user_gpio_set_value(CH9329_RST_PIN, 1);
    // uni_msleep(1000);
    user_gpio_set_value(CH9329_RST_PIN, 0);
}

void ch9329_send_kb_data(hid_keyboard_modifier_bm_t modifier, uint8_t keycode[6]) {
    uint8_t buffer[14];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_KB_GENERAL_DATA;
    buffer[index++] = 8;

    buffer[index++] = modifier;
    buffer[index++] = 0x00;
    memcpy(&buffer[index], keycode, 6);
    index += 6;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

void ch9329_send_kb_media_acpi_data(uint16_t media) {
    uint8_t buffer[8];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_MEDIA_DATA;
    buffer[index++] = 2;

    buffer[index++] = (uint8_t)(media>>8);
    buffer[index++] = (uint8_t)media;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

void ch9329_send_kb_media_data(uint32_t media) {
    uint8_t buffer[10];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_MEDIA_DATA;
    buffer[index++] = 4;

    buffer[index++] = (uint8_t)(media>>24);
    buffer[index++] = (uint8_t)(media>>16);
    buffer[index++] = (uint8_t)(media>>8);
    buffer[index++] = (uint8_t)media;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

void ch9329_send_mouse_abs_data(uint8_t button, uint16_t x_coord, uint16_t y_coord, int8_t scroll) {
    uint8_t buffer[13];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_MS_ABS_DATA;
    buffer[index++] = 7;

    buffer[index++] = 0x02;
    buffer[index++] = button & 0x07;
    buffer[index++] = (uint8_t)x_coord;
    buffer[index++] = x_coord >> 8;
    buffer[index++] = (uint8_t)y_coord;
    buffer[index++] = y_coord >> 8;
    buffer[index++] = (uint8_t)scroll;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

void ch9329_send_mouse_rel_data(uint8_t button, uint8_t x_offset, uint8_t y_offset, int8_t scroll) {
    uint8_t buffer[11];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_MS_REL_DATA;
    buffer[index++] = 5;

    buffer[index++] = 0x01;
    buffer[index++] = button & 0x07;
    buffer[index++] = x_offset;
    buffer[index++] = y_offset;
    buffer[index++] = (uint8_t)scroll;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

void ch9329_send_my_hid_data(uint8_t* data, uint8_t length) {
    uint8_t* buffer = (uint8_t*) malloc(length + 6);
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_SEND_MY_HID_DATA;
    buffer[index++] = length;

    memcpy(&buffer[5], data, length);
    index = index + length;

    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);

    free(buffer);
}

void ch9329_read_my_hid_data(uint8_t* rec_data, uint8_t* resolve_data) {
    uint8_t checksum = ch9329_generate_checksum(rec_data);
    uint8_t length = rec_data[4];

    if (checksum == rec_data[length + 5]) {
        memcpy(resolve_data, &rec_data[5], length);
    }
}

static void ch9329_get_config(void) {
    uint8_t buffer[6];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_GET_PARA_CFG;
    buffer[index++] = 0;
    
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    uart_send_bytes((char*)buffer, index);
}

static void process_frame(const uint8_t *frame, int frame_len) {
    uint8_t cmd = frame[3];

    LOGT(TAG, "data received cmd : %2x", cmd);

    switch (cmd) {
        case FRAME_CMD_READ_MY_HID_DATA:
        {
            if (hid_data_callback != NULL)
            {
                uint8_t data_len = frame[4];
                hid_data_callback(&frame[5], data_len);
            }
            break;
        }
        case (FRAME_CMD_GET_PARA_CFG | 0x80):
        {
            chip_config.working_mode = (chip_working_mode_e)frame[5];
            chip_config.trans_mode = (chip_trans_mode_e)frame[6];
            chip_config.uart_addr = frame[7];
            chip_config.uart_baud = (uint32_t)frame[8] << 24 | (uint32_t)frame[9] << 16
                                  | (uint32_t)frame[10] << 8 | (uint32_t)frame[11];
            chip_config.reserved1 = (uint16_t)frame[12] << 8 | frame[13];
            chip_config.uart_pack_interval = (uint16_t)frame[14] << 8 | frame[15];
            chip_config.vid = (uint16_t)frame[17] << 8 | frame[16];
            chip_config.pid = (uint16_t)frame[19] << 8 | frame[18];
            chip_config.usb_interval = (uint16_t)frame[20] << 8 | frame[21];
            chip_config.usb_up_delay = (uint16_t)frame[22] << 8 | frame[23];
            chip_config.usb_auto_enter = frame[24];
            memcpy(&chip_config.usb_enter_simble, &frame[25], 8);
            memcpy(&chip_config.usb_filter_string, &frame[33], 8);
            chip_config.usb_string_enable = frame[41];
            chip_config.usb_quick_upload = frame[42];
            memcpy(&chip_config.reserved2, frame[43], 12);

            LOGT(TAG, "working mode:%x", chip_config.working_mode);
            LOGT(TAG, "trans mode:%x", chip_config.trans_mode);
            LOGT(TAG, "addr:%x", chip_config.uart_addr);
            LOGT(TAG, "uart_baud:%d", chip_config.uart_baud);
            LOGT(TAG, "vid:%x pid:%x", chip_config.vid, chip_config.pid);
            break;
        }
    }
}

void ch9329_register_data_handler(hid_data_callback_t cb) {
    hid_data_callback = cb;
}
