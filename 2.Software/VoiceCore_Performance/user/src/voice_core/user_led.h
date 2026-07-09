#ifndef _USER_LED_H
#define _USER_LED_H

#include "user_gpio.h"

/* LED GPIO pins - configure according to your hardware */
#define LED_COLOR_RED_GPIO      GPIO_NUM_A25
#define LED_COLOR_GREEN_GPIO    GPIO_NUM_A26
#define LED_COLOR_BLUE_GPIO     GPIO_NUM_A27

typedef enum ledColor {
    kLedColorNone = 0,
    kLedColorRed,
    kLedColorGreen,
    kLedColorBlue,
}led_color_e;

typedef enum device_state {
    kDeviceStateStarting = 0,
    kDeviceStateSleeping,
    kDeviceStateWorking,
    kDeviceStateActive,
    kDeviceStateWarning,
    kDeviceStateError,
}device_state_e;

void init_led(void);
void set_led_state(device_state_e state);

#endif
