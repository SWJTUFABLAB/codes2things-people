<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>课程日志｜从代码到实物：DIY 半导体设备</title>
<style>
  body{max-width:760px;margin:0 auto;padding:24px 18px 40px;background:#fff;color:#333;
       font:15px/1.75 -apple-system,"PingFang SC","Microsoft YaHei",sans-serif;}
  nav{border-bottom:1px solid #e5e5e5;padding-bottom:12px;margin-bottom:24px;font-size:14px;}
  nav a{color:#2f6bd8;text-decoration:none;margin-right:10px;}
  nav a.on{font-weight:700;color:#14346b;}
  h1{font-size:20px;color:#14346b;margin:0 0 8px;}
  h2{font-size:18px;color:#14346b;margin:26px 0 14px;padding-bottom:8px;border-bottom:1px solid #eee;}
  .sub{color:#888;font-size:13px;margin-bottom:22px;}
  p{color:#444;margin:0 0 12px;}
  .toc a{display:block;padding:9px 0;border-bottom:1px dashed #eee;color:#333;text-decoration:none;}
  .toc a:hover{color:#2f6bd8;}
  section{margin:28px 0;padding-top:8px;}
  .back{font-size:13px;color:#2f6bd8;text-decoration:none;}
  footer{border-top:1px solid #e5e5e5;margin-top:34px;padding-top:14px;font-size:14px;color:#888;}
</style>
</head>
<body id="top">

<nav>
  <a href="#top" class="on">首页</a>
  <a href="#s0">0</a><a href="#s1">1</a><a href="#s2">2</a><a href="#s3">3</a>
  <a href="#s4">4</a><a href="#s5">5</a><a href="#s6">6</a><a href="#s7">7</a>
</nav>

<h1>从代码到实物：DIY 半导体设备</h1>
<p class="sub">西南交通大学 · 2026 级大一半导体专业陈天雷 · 课程个人日志</p>

<h2>日志目录</h2>
<div class="toc">
  <a href="#s0">0　个人与课程简介</a>
  <a href="#s1">1　Git 项目管理</a>
  <a href="#s2">2　3D 设计与打印</a>
  <a href="#s3">3　电子焊接</a>
  <a href="#s4">4　C 语言与嵌入式</a>
  <a href="#s5">5　电机与中期项目</a>
  <a href="#s6">6　PCB 与讲座参观</a>
  <a href="#s7">7    实践出真知</a>
</div>

<section id="s0">
  <h2>0　个人与课程简介</h2>
  <p>我是陈天雷，2026112703，大功率半导体专业新生，中期项目制作    乐鑫ESP32S3WROOM1和舵机来控制机器猫做俯卧撑，期末项目打算用stm32f407vet6来外接功放模块讲解stm32f103c8t6封装工艺</p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s1">
  <h2>1　Git 项目管理</h2>
  <p>10月学会stm32简单寄存器开发 此时未学会ESP-IDF CMAKE开发</p>
<p><img src="B6564DA11C5165F49F84E5BD2BE78569.jpg" alt="个人照"<p>
 <p>意识到keil5 Arduino开发盈利属于侵权行为 转战 IDF 和IDE<p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s2">
  <h2>2　3D 设计与打印</h2>
  <p>在下面</p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s3">
  <h2>3　电子焊接</h2>
  <p><img src="C986B81B32D89F345BE0489B57A04FBD.jpg"<p>
<p><img src="148DBEE7692D76C7847593516C5A18E7.jpg"<p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s4">
  <h2>4   C 语言与嵌入式</h2>
<p><img src="E4B86565379DDE24AD6A6CB27F66A82D.jpg"<p>
  <p>#include <stdio.h>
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
    }</p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>![输入图片说明](540E33F4F73727DD67ACD43B51804339.jpg)

<section id="s5">
  <h2>5　电机与中期项目</h2>
  <p><img src="805368C4F9AC4693F63516A4873D2C1F.jpg"<p>
<p><img src="9BD3C7153110E3D4311959AD3965C372.jpg"<p>
<p>期末项目最新进展<p>
<p><img src="9dc31aef42e3894c01863dee3dabdfc3.jpg"<p>
<p><img src="0BABC9A2279C3BF88F9389119DB45688.jpg"<p>
<p><img src="490F527437353C66CE8BE874BFA6F1DE.jpg"<p>
<p><img src="629D6A23B6114A72DF6E4E5D1F82DD5F.jpg"<p>
<p><img src="17D158B502BF0F42585385FAA2709FDD.jpg“<p>
<p><img src="17D158B502BF0F42585385FAA2709FDD.jpg"<p>
<p>成员风采--一天速通期末项目队<p>
<p>我们团队三人分工明确，具有嵌入式工程师、硬件工程师和建模师 同时3人口才很好，可以担任销售以及产品经理。龚治淳作为硬件工程师 陈睿康作为建模师 陈天雷作为嵌入式工程师<p>
<p><img src="E0AD701DAC82E0BF900C14CEF3CD9517.jpg"<p>
<p><img src="4AD7BC69F78EDB080DBB6579080FF9C0.jpg"<p>
<p><img src="0C2C527A770C1019613E0911C8FF709C.jpg"<P>
<p><img src="EE7AAD1A4D384A9E4B49D7507E2FBF92.jpg"<p>
<p><img src="A6CEEA6344D4D9BDB2A97EED6B8B5719.jpg"<P>
<p>程序Freertos代码<p>
<p><img src="540E33F4F73727DD67ACD43B51804339.jpg"<p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s6">
  <h2>6　PCB 与讲座参观</h2>
  <p><img src="1D95B5FE15E217C5DA620AAB242B4D10.jpg"<p>
<p><img src="C986B81B32D89F345BE0489B57A04FBD.jpg"<p>
<p>这是在东方电气参观的一个美国产的集成电路<p>
  <a class="back" href="#top">↑ 返回目录</a>
</section>

<section id="s7">
  <h2>7   实践出真知</h2>
  <p><img src="DB889DB3B99B0191E6222E41CB3B4609.jpg"</p>
 <p>鼠标不灵敏 控制变量法找到机械编码器与滚轮接触不严 哈哈 这是我这学期唯一骄傲的事<p>
  <a class="back" href="#top">↑ 返回目录</a>

</section>

<footer>
  课程日志 · 共 8 篇 · 最后更新 2026.12
</footer>

</body>
</html>