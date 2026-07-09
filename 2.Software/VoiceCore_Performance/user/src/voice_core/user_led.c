#include "user_led.h"
#include "uni_log.h"

#define TAG "user_led"

static led_color_e current_color;

static void led_set_color(led_color_e color);

void init_led(void) {
    /* Initialize LED GPIOs as output, default off */
    user_gpio_set_mode(LED_COLOR_RED_GPIO, GPIO_MODE_OUT);
    user_gpio_set_mode(LED_COLOR_GREEN_GPIO, GPIO_MODE_OUT);
    user_gpio_set_mode(LED_COLOR_BLUE_GPIO, GPIO_MODE_OUT);

    // user_gpio_set_value(LED_COLOR_RED_GPIO, 1);
    // user_gpio_set_value(LED_COLOR_GREEN_GPIO, 1);
    // user_gpio_set_value(LED_COLOR_BLUE_GPIO, 1);

    led_set_color(kLedColorRed);
    uni_msleep(500);
    led_set_color(kLedColorGreen);
    uni_msleep(500);
    led_set_color(kLedColorBlue);
    uni_msleep(500);
    led_set_color(kLedColorNone);
}

static void led_set_color(led_color_e color) {
    switch (color) {
        case kLedColorRed: {
            user_gpio_set_value(LED_COLOR_RED_GPIO, 0);
            user_gpio_set_value(LED_COLOR_GREEN_GPIO, 1);
            user_gpio_set_value(LED_COLOR_BLUE_GPIO, 1);
            break;
        }
        case kLedColorGreen: {
            user_gpio_set_value(LED_COLOR_RED_GPIO, 1);
            user_gpio_set_value(LED_COLOR_GREEN_GPIO, 0);
            user_gpio_set_value(LED_COLOR_BLUE_GPIO, 1);
            break;
        }
        case kLedColorBlue: {
            user_gpio_set_value(LED_COLOR_RED_GPIO, 1);
            user_gpio_set_value(LED_COLOR_GREEN_GPIO, 1);
            user_gpio_set_value(LED_COLOR_BLUE_GPIO, 0);
            break;
        }
        case kLedColorNone: {
            user_gpio_set_value(LED_COLOR_RED_GPIO, 1);
            user_gpio_set_value(LED_COLOR_GREEN_GPIO, 1);
            user_gpio_set_value(LED_COLOR_BLUE_GPIO, 1);
            break;
        }
    }
}

void set_led_state(device_state_e state) {
    switch (state) {
        case kDeviceStateStarting: {
            led_set_color(kLedColorRed);
            break;
        }
        case kDeviceStateSleeping: {
            led_set_color(kLedColorNone);
            break;
        }
        case kDeviceStateWorking: {
            led_set_color(kLedColorGreen);
            break;
        }
        case kDeviceStateActive: {
            led_set_color(kLedColorBlue);
            break;
        }
        case kDeviceStateWarning: {
            break;
        }
        case kDeviceStateError: {
            led_set_color(kLedColorRed);
            break;
        }
    }
}
