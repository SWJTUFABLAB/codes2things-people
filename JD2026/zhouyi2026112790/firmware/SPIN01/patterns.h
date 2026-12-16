// ============================================================
//  patterns.h —— 六种玩法（模式状态机）
//  所有模式只依赖运动内核，不需要任何传感器
// ============================================================
#pragma once
#include <Arduino.h>

enum ToyMode : uint8_t {
  MODE_ROULETTE = 0,   // 轮盘
  MODE_METRONOME,      // 节拍器
  MODE_BREATHE,        // 呼吸
  MODE_SPIN,           // 陀螺
  MODE_SWEEP,          // 扫描
  MODE_MANUAL,         // 手动
  MODE_COUNT
};

namespace patterns {

void begin();
void select(uint8_t m);
void next();
void update();                 // 10ms 调一次
void trigger();                // GO：开始 / 重来 / 手动到位 / 归零
void stopAll();                // 平滑停止

uint8_t current();
const char* name(uint8_t m);
int8_t landed();               // 轮盘结果 0..11，未结算为 -1
bool takeBeat();               // 取走一次节拍事件

void  setParam(const char* key, float v);   // bpm / amp / per / spd
float getParam(const char* key);
void  gotoAngle(float deg);                 // 手动模式转到绝对角度

}  // namespace patterns
