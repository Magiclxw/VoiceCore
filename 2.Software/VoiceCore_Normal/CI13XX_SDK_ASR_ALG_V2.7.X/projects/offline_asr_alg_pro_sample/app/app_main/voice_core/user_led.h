#ifndef _USER_LED_H
#define _USER_LED_H

#include "ci130x_gpio.h"
#include "FreeRTOS.h"
#include "timers.h"

#define LED_COLOR_BLUE_GPIO     pin_0
#define LED_COLOR_RED_GPIO      pin_1
#define LED_COLOR_GREEN_GPIO    pin_4

typedef enum ledColor {
    kLedColorNone = 0,
    kLedColorRed,
    kLedColorGreen,
    kLedColorBlue,
    kLedColorWhite,
}led_color_e;

typedef enum device_state {
    kDeviceStateStarting = 0,
    kDeviceStateSleeping,
    kDeviceStateWorking,
    kDeviceStateActive,
    kDeviceStateWarning,
    kDeviceStateError,
}device_state_e;

void init_led();
void set_led_state(device_state_e state);
void led_start_blink(led_color_e on_color, led_color_e off_color);
void led_stop_blink();

#endif