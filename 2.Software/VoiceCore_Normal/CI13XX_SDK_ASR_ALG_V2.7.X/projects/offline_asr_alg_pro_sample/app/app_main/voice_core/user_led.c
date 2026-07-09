#include "user_led.h"
#include "ci130x_scu.h"
#include "ci130x_dpmu.h"

static led_color_e current_color;
static TimerHandle_t blink_timer = NULL;
static led_color_e blink_on_color = kLedColorNone;
static led_color_e blink_off_color = kLedColorNone;

static void led_set_color(led_color_e color);
static void blink_timer_callback(TimerHandle_t xTimer);

void init_led() {
    // /*使能晶振IO用作GPIO功能*/
    dpmu_osc_pad_for_gpio(ENABLE);              //PA0和PA1用作GPIO，必须把晶振功能关闭

    scu_set_device_gate((unsigned int)PA,ENABLE);
    scu_set_device_gate((unsigned int)PC,ENABLE);
    
    /*PA0引脚初始化*/
    dpmu_set_io_reuse(PA0,FIRST_FUNCTION);      //初始化为GPIO功能
    dpmu_set_adio_reuse(PA0,DIGITAL_MODE);      //初始化为数字功能，默认是模拟功能
    dpmu_set_io_direction(PA0,DPMU_IO_DIRECTION_OUTPUT);  //初始化引脚为输出模式
    /*PA1引脚初始化*/
    dpmu_set_io_reuse(PA1,FIRST_FUNCTION);      //初始化为GPIO功能
    dpmu_set_adio_reuse(PA1,DIGITAL_MODE);      //初始化为数字功能，默认是模拟功能
    dpmu_set_io_direction(PA1,DPMU_IO_DIRECTION_OUTPUT);  //初始化引脚为输出模式
    /*PC4引脚初始化*/
    dpmu_set_io_reuse(PC4,SECOND_FUNCTION);      //初始化为GPIO功能
    dpmu_set_adio_reuse(PC4,DIGITAL_MODE);      //初始化为数字功能，默认是模拟功能
    dpmu_set_io_direction(PC4,DPMU_IO_DIRECTION_OUTPUT);  //初始化引脚为输出模式

    /*PC的pin_4，配置GPIO输出模式*/
    gpio_set_output_mode(PA, LED_COLOR_RED_GPIO | LED_COLOR_BLUE_GPIO);                     //GPIO的pin脚配置成输出模式
    gpio_set_output_mode(PC, LED_COLOR_GREEN_GPIO);

    // gpio_set_output_level_single(PA,LED_COLOR_RED_GPIO,1);            //输出高电平
    // gpio_set_output_level_single(PC,LED_COLOR_GREEN_GPIO,1);            //输出高电平
    // gpio_set_output_level_single(PA,LED_COLOR_BLUE_GPIO,1);            //输出高电平
    led_set_color(kLedColorRed);
    vTaskDelay(pdMS_TO_TICKS(500));
    led_set_color(kLedColorGreen);
    vTaskDelay(pdMS_TO_TICKS(500));
    led_set_color(kLedColorBlue);
    vTaskDelay(pdMS_TO_TICKS(500));
    led_set_color(kLedColorNone);

    blink_timer = xTimerCreate("blink_timer", pdMS_TO_TICKS(200), pdTRUE,
                                NULL, blink_timer_callback);
}

static void led_set_color(led_color_e color) {
    switch (color) {
        case kLedColorRed: {
            gpio_set_output_level_single(PA, LED_COLOR_RED_GPIO, 0);
            gpio_set_output_level_single(PC, LED_COLOR_GREEN_GPIO, 1);
            gpio_set_output_level_single(PA, LED_COLOR_BLUE_GPIO, 1);
            break;
        }
        case kLedColorGreen: {
            gpio_set_output_level_single(PA, LED_COLOR_RED_GPIO, 1);
            gpio_set_output_level_single(PC, LED_COLOR_GREEN_GPIO, 0);
            gpio_set_output_level_single(PA, LED_COLOR_BLUE_GPIO, 1);
            break;
        }
        case kLedColorBlue: {
            gpio_set_output_level_single(PA, LED_COLOR_RED_GPIO, 1);
            gpio_set_output_level_single(PC, LED_COLOR_GREEN_GPIO, 1);
            gpio_set_output_level_single(PA, LED_COLOR_BLUE_GPIO, 0);
            break;
        }
        case kLedColorWhite: {
            gpio_set_output_level_single(PA, LED_COLOR_RED_GPIO, 0);
            gpio_set_output_level_single(PC, LED_COLOR_GREEN_GPIO, 0);
            gpio_set_output_level_single(PA, LED_COLOR_BLUE_GPIO, 0);
            break;
        }
        case kLedColorNone: {
            gpio_set_output_level_single(PA, LED_COLOR_RED_GPIO, 1);
            gpio_set_output_level_single(PC, LED_COLOR_GREEN_GPIO, 1);
            gpio_set_output_level_single(PA, LED_COLOR_BLUE_GPIO, 1);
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

void led_start_blink(led_color_e on_color, led_color_e off_color) {
    blink_on_color = on_color;
    blink_off_color = off_color;
    xTimerStart(blink_timer, 0);
}

void led_stop_blink() {
    xTimerStop(blink_timer, 0);
}

static void blink_timer_callback(TimerHandle_t xTimer){
    static uint8_t state = 0;
    if (state == 0) {
        led_set_color(blink_on_color);
        state = 1;
    } else {
        led_set_color(blink_off_color);
        state = 0;
    }
}