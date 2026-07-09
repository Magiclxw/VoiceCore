#include "user_ch9329.h"
#include "ci130x_uart.h"
#include "stdlib.h"
#include "string.h"
#include "ci_log.h"
#include "ci130x_gpio.h"
#include "ci130x_dpmu.h"

#define TAG "auto_gpio"


chip_conifg_t chip_config = {0};
static rx_state_t rx_state = RX_STATE_IDLE;
static uint8_t rx_frame[260];
static int rx_index = 0;
static uint8_t expected_len = 0;
static uint8_t calc_sum = 0;


static void ch9329_get_config();
static void process_frame(const uint8_t *frame, int frame_len);
static hid_data_callback_t hid_data_callback = NULL;

// 计算累加和（从帧头到数据区末尾）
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

/*UART的中断服务函数*/
void UART1_IRQHandler(void)
{
    /*接收数据*/
    if (UART1->UARTMIS & (1UL << UART_RXInt))
    {
        //here FIFO DATA must be read out
        uint8_t received_byte = UartPollingReceiveData(UART1);
        uart_rx_byte_handler(received_byte);
    }
    UART_IntClear(UART1,UART_AllInt);
}

static void uart_send_bytes(char *buffer,int length)
{
	for(int index = 0; index < length; index++)
	{
		UartPollingSenddata((UART_TypeDef*)UART_PROTOCOL_NUMBER, buffer[index]);
	}
}

void uart_rx_byte_handler(uint8_t byte) {
    switch (rx_state) {
        case RX_STATE_IDLE:
            if (byte == 0x57) {
                rx_frame[0] = byte;
                rx_index = 1;
                calc_sum = byte;
                rx_state = RX_STATE_GOT_HEAD1;
            }
            break;

        case RX_STATE_GOT_HEAD1:
            if (byte == 0xAB) {
                rx_frame[1] = byte;
                rx_index = 2;
                calc_sum += byte;
                rx_state = RX_STATE_GOT_HEAD2;
            } else {
                reset_rx_state();
                // 当前字节可能为新帧头，重新处理
                uart_rx_byte_handler(byte);
            }
            break;

        case RX_STATE_GOT_HEAD2:
            rx_frame[2] = byte;   // 地址码
            rx_index = 3;
            calc_sum += byte;
            rx_state = RX_STATE_ADDR;
            break;

        case RX_STATE_ADDR:
            rx_frame[3] = byte;   // 命令码
            rx_index = 4;
            calc_sum += byte;
            rx_state = RX_STATE_CMD;
            break;

        case RX_STATE_CMD:
            rx_frame[4] = byte;   // 长度
            rx_index = 5;
            calc_sum += byte;
            expected_len = byte;
            if (expected_len == 0) {
                rx_state = RX_STATE_CHECK;
            } else {
                rx_state = RX_STATE_DATA;
            }
            break;

        case RX_STATE_DATA:
            rx_frame[rx_index] = byte;
            calc_sum += byte;
            rx_index++;
            if (rx_index == 5 + expected_len) {
                rx_state = RX_STATE_CHECK;
            }
            break;

        case RX_STATE_CHECK:
            rx_frame[rx_index] = byte;   // 存储校验和
            if (calc_sum == byte) {
                // user_callback(rx_frame, rx_index + 1);
                // uart_send_bytes((const char*)rx_frame, rx_index + 1);
                process_frame(rx_frame, rx_index + 1);
            }
            reset_rx_state();
            break;

        default:
            reset_rx_state();
            break;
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

void init_ch9329() {
    // 初始化CH9329复位引脚
    dpmu_set_io_reuse(PA4,FIRST_FUNCTION);               //设置引脚功能复用为GPIO
    dpmu_set_io_direction(PA4,DPMU_IO_DIRECTION_OUTPUT); //设置引脚功能为输出模式
    dpmu_set_io_open_drain(PA4,ENABLE);
    dpmu_set_io_pull(PA4,DPMU_IO_PULL_UP);          //设置关闭上下拉

    gpio_set_output_mode(PA4,pin_4);                      //GPIO的pin脚配置成输出模式

    UARTInterruptConfig(UART1, UART_BaudRate115200);
    ch9329_get_config();
}

void reset_ch9329() {
  gpio_set_output_level_single(PA4,pin_4,1);            //输出低电平
  vTaskDelay(pdMS_TO_TICKS(200));
  gpio_set_output_level_single(PA4,pin_4,0);            //输出低电平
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

    // 计算校验和（不包括校验和自身）
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // 发送完整帧
    uart_send_bytes((const char*)buffer, index);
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

    // 计算校验和（不包括校验和自身）
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // 发送完整帧
    // user_uart_send((const char*)buffer, index);
    uart_send_bytes((const char*)buffer, index);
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

    // 计算校验和（不包括校验和自身）
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // 发送完整帧
    uart_send_bytes((const char*)buffer, index);
}

/*
* @scroll : 0x01---0x7F，表示向上滚动，单位：齿数；
*/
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

    // 计算校验和（不包括校验和自身）
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // 发送完整帧
    uart_send_bytes((const char*)buffer, index);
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

    // 计算校验和（不包括校验和自身）
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // 发送完整帧
    uart_send_bytes((const char*)buffer, index);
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

    uart_send_bytes((const char*)buffer, index);

    free(buffer);
}

void ch9329_read_my_hid_data(uint8_t* rec_data, uint8_t* resolve_data) {
    uint8_t checksum = ch9329_generate_checksum(rec_data);
    uint8_t length = rec_data[4];

    if (checksum == rec_data[length + 5]) {
        memcpy(resolve_data, &rec_data[5], length);
    }
}

static void ch9329_get_config() {
    uint8_t buffer[6];
    uint8_t index = 0;

    buffer[index++] = FRAME_HEAD_H;
    buffer[index++] = FRAME_HEAD_L;
    buffer[index++] = FRAME_ADDR;
    buffer[index++] = FRAME_CMD_GET_PARA_CFG;
    buffer[index++] = 0;
    
    uint8_t checksum = ch9329_generate_checksum(buffer);
    buffer[index++] = checksum;

    // user_uart_send((const char*)buffer, index);
    uart_send_bytes((const char*)buffer, index);
}

static void process_frame(const uint8_t *frame, int frame_len) {
    uint8_t cmd = frame[3];

    mprintf("data received cmd : %2x\r\n", cmd);
    for (int i = 0; i < frame_len; i++) {
        mprintf("%x ", frame[i]);
    }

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
            chip_config.uart_baud = frame[8] << 24 | frame[9] << 16 | frame[10] << 8 | frame[11];
            chip_config.reserved1 = frame[12] << 8 | frame[13];
            chip_config.uart_pack_interval = frame[14] << 8 | frame[15];
            chip_config.vid = frame[17] << 8 | frame[16];
            chip_config.pid = frame[19] << 8 | frame[18];
            chip_config.usb_interval = frame[20] << 8 | frame[21];
            chip_config.usb_up_delay = frame[22] << 8 | frame[23];
            chip_config.usb_auto_enter = frame[24];
            memcpy(&chip_config.usb_enter_simble, &frame[25], 8);
            memcpy(&chip_config.usb_filter_string, &frame[33], 8);
            chip_config.usb_string_enable = frame[41];
            chip_config.usb_quick_upload = frame[42];
            memcpy(&chip_config.reserved2, frame[43], 12);
            mprintf("working mode:%x\r\n", chip_config.working_mode);
            mprintf("trans mode:%x\r\n", chip_config.trans_mode);
            mprintf("addr:%x\r\n", chip_config.uart_addr);
            mprintf("uart_baud:%d\r\n", chip_config.uart_baud);
            mprintf("reserved1:%x\r\n", chip_config.reserved1);
            mprintf("uart_pack_interval:%x\r\n", chip_config.uart_pack_interval);
            mprintf("vid:%x\r\n", chip_config.vid);
            mprintf("pid:%x\r\n", chip_config.pid);
            mprintf("usb_interval:%d\r\n", chip_config.usb_interval);
            mprintf("usb_up_delay:%d\r\n", chip_config.usb_up_delay);
            mprintf("usb_auto_enter:%d\r\n", chip_config.usb_auto_enter);
            mprintf("usb_string_enable:%d\r\n", chip_config.usb_string_enable);
            mprintf("usb_quick_upload:%d\r\n", chip_config.usb_quick_upload);

            break;
        }
    }
}

void ch9329_register_data_handler(hid_data_callback_t cb) {
    hid_data_callback = cb;
}