#个人介绍
大功率半导体一班新生陈天雷
选课原因：带电工科版本答案
想制作可以参加机甲大师比赛的轮腿机器人
经历了电路距离设置十失误 OLED屏幕也亮不起来 现在这只猫只能做俯卧撑 如果能重来 我还是坚持自己做不买开源产品 哪怕这个电子垃圾得不到分
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_log.h"

#define SERVO_PIN           0
#define SERVO_LEDC_MODE     LEDC_LOW_SPEED_MODE
#define SERVO_LEDC_TIMER    LEDC_TIMER_0
#define SERVO_LEDC_CHAN     LEDC_CHANNEL_0
#define SERVO_FREQ_HZ       50
#define SERVO_DUTY_RES      LEDC_TIMER_14_BIT

static const char *TAG = "SERVO";

static uint32_t us_to_duty(uint32_t us) {
    return (us * (1 << SERVO_DUTY_RES)) / (1000000 / SERVO_FREQ_HZ);
}

void servo_init(void) {
    ledc_timer_config_t timer_conf = {
        .speed_mode      = SERVO_LEDC_MODE,
        .timer_num       = SERVO_LEDC_TIMER,
        .duty_resolution = SERVO_DUTY_RES,
        .freq_hz         = SERVO_FREQ_HZ,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    ledc_channel_config_t chan_conf = {
        .gpio_num   = SERVO_PIN,
        .speed_mode = SERVO_LEDC_MODE,
        .channel    = SERVO_LEDC_CHAN,
        .timer_sel  = SERVO_LEDC_TIMER,
        .intr_type  = LEDC_INTR_DISABLE,
        .duty       = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&chan_conf));
}

void servo_set_angle(float angle) {
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;
    uint32_t us = (uint32_t)(500 + (angle / 180.0f) * 2000);
    ledc_set_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHAN, us_to_duty(us));
    ledc_update_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHAN);
    ESP_LOGI(TAG, "角度 %.0f 度 (%lums)", angle, us);
}

void app_main(void) {
    servo_init();
    vTaskDelay(pdMS_TO_TICKS(500));

    while (1) {
        servo_set_angle(0);
        vTaskDelay(pdMS_TO_TICKS(1500));

        servo_set_angle(90);
        vTaskDelay(pdMS_TO_TICKS(1500));

        servo_set_angle(180);
        vTaskDelay(pdMS_TO_TICKS(1500));

        servo_set_angle(90);
        vTaskDelay(pdMS_TO_TICKS(1500));
    }
}![输入图片说明](c7b98597f38360b0edd2f0ed4d59fab7.jpg)![输入图片说明](0885812852e3f7d796c27defa074387b.jpg)