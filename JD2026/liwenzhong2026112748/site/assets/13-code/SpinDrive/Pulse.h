#include <driver/ledc.h>
#include <esp_timer.h>
// Fixed bare shaft only. No driver enable or speed feedback.
constexpr int STEP=3, DIR=2;
constexpr auto mode=LEDC_LOW_SPEED_MODE;
constexpr auto channel=LEDC_CHANNEL_0;
constexpr auto timerId=LEDC_TIMER_0;
volatile bool tripped=false;
volatile int64_t deadline=0;
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
esp_timer_handle_t monitor;
int outputHz=0;
bool driveReady=false;
void guardTick(void*){
 int64_t t=esp_timer_get_time();
 portENTER_CRITICAL(&guard);
 if(deadline && (t>=deadline||!digitalRead(0)))tripped=true;
 bool kill=tripped;
 portEXIT_CRITICAL(&guard);
 if(kill)ledc_stop(mode,channel,0);
}
bool initDrive(){
 digitalWrite(STEP,LOW);pinMode(STEP,OUTPUT);
 digitalWrite(DIR,HIGH);pinMode(DIR,OUTPUT);
 ledc_timer_config_t tm={};
 tm.speed_mode=mode;tm.timer_num=timerId;tm.duty_resolution=LEDC_TIMER_12_BIT;
 tm.freq_hz=40;tm.clk_cfg=LEDC_USE_APB_CLK;
 if(ledc_timer_config(&tm)!=ESP_OK)return false;
 ledc_channel_config_t ch={};
 ch.gpio_num=STEP;ch.speed_mode=mode;ch.channel=channel;ch.timer_sel=timerId;
 if(ledc_channel_config(&ch)!=ESP_OK||ledc_stop(mode,channel,0)!=ESP_OK)return false;
 // Validate the timer range with output disabled and zero duty.
 if(ledc_set_freq(mode,timerId,4000)!=ESP_OK||ledc_set_freq(mode,timerId,40)!=ESP_OK)return false;
 esp_timer_create_args_t a={};a.callback=guardTick;a.name="spinGuard";
 return esp_timer_create(&a,&monitor)==ESP_OK&&esp_timer_start_periodic(monitor,5000)==ESP_OK;
}
void haltDrive(){
 if(driveReady&&ledc_stop(mode,channel,0)!=ESP_OK)ESP.restart();
 outputHz=0;
 portENTER_CRITICAL(&guard);
 deadline=0;tripped=false;
 portEXIT_CRITICAL(&guard);
}
bool drive(int hz){
 if(!driveReady||tripped||!digitalRead(0)||hz<40||hz>4000)return false;
 int64_t t=esp_timer_get_time();
 portENTER_CRITICAL(&guard);
 if(deadline&&t>=deadline)tripped=true;
 deadline=t+150000;
 portEXIT_CRITICAL(&guard);
 if(tripped)return false;
 if(outputHz!=hz){
  if(ledc_set_freq(mode,timerId,hz)!=ESP_OK)return false;
  if(!outputHz&&(ledc_set_duty(mode,channel,2048)!=ESP_OK||ledc_update_duty(mode,channel)!=ESP_OK))return false;
  outputHz=hz;
 }
 return !tripped;
}
