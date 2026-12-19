#include "Arduino.h"
#include <stdint.h>

#include "heartRate.h"

int16_t IR_AC_Max = 20;
int16_t IR_AC_Min = -20;

int16_t IR_AC_Signal_Current = 0;
int16_t IR_AC_Signal_Previous;
int16_t IR_AC_Signal_min = 0;
int16_t IR_AC_Signal_max = 0;
int16_t IR_Average_Estimated;

int16_t positiveEdge = 0;
int16_t negativeEdge = 0;
int32_t ir_avg_reg = 0;
int S_AND_X=0;
int16_t cbuf[32];
uint8_t offset = 0;
uint32_t old_time = 0;
static const uint16_t FIRCoeffs[12] = { 172, 321, 579, 927, 1360, 1858, 2390, 2916, 3391, 3768, 4012, 4096 };

// 心率监测函数：接收一个采样值和采样编号
// 当检测到心跳时返回true
// 建议使用四个采样值的移动平均值在屏幕上显示
bool checkForBeat(int32_t sample) {
  bool beatDetected = false;  // 心跳检测标志，初始化为未检测到
  
  // 保存当前状态（将当前信号值存入前一个信号值变量）
  IR_AC_Signal_Previous = IR_AC_Signal_Current;

  // 这行用于调试时查看信号值（取消注释可在串口输出当前信号）
  //Serial.print("Signal_Current: ");
  //Serial.println(IR_AC_Signal_Current);

  // 处理下一个数据样本：
  // 1. 估算直流分量（通过平均器获取基线值）
  IR_Average_Estimated = averageDCEstimator(&ir_avg_reg, sample);
  // 2. 去除直流分量后，通过低通FIR滤波器获取交流分量（心跳信号主要在交流部分）
  IR_AC_Signal_Current = lowPassFIRFilter(sample - IR_Average_Estimated);

  //  Serial.print(sample);Serial.print(" ");
  // Serial.println(IR_AC_Signal_Current);
  // 检测正向过零点（上升沿）：前一个信号为负，当前信号为非负
  if ((IR_AC_Signal_Previous < 0) & (IR_AC_Signal_Current >= 0)) {

    // 保存当前周期内的交流信号最大值和最小值
    IR_AC_Max = IR_AC_Signal_max;  // 更新交流信号最大值
    IR_AC_Min = IR_AC_Signal_min;  // 更新交流信号最小值

    positiveEdge = 1;  // 标记检测到上升沿
    negativeEdge = 0;  // 清除下降沿标记
     S_AND_X=1;
    //Serial.println(millis() - old_time);
    //old_time = millis();


    IR_AC_Signal_max = 0;  // 重置交流信号最大值，为下一个周期做准备

    // 判断信号波动范围是否在合理区间（20-1000）
    // 该范围可根据传感器性能和实际环境调整，过滤噪声干扰
    if ((IR_AC_Max - IR_AC_Min) > 20 & (IR_AC_Max - IR_AC_Min) < 1000) {
      // 满足条件，判定为心跳
      beatDetected = true;
    }
  }

  // 检测负向过零点（下降沿）：前一个信号为正，当前信号为非正
  if ((IR_AC_Signal_Previous > 0) & (IR_AC_Signal_Current <= 0)) {
    positiveEdge = 0;  // 清除上升沿标记
    negativeEdge = 1;  // 标记检测到下降沿
     S_AND_X=2;
    IR_AC_Signal_min = 0;  // 重置交流信号最小值，为下一个周期做准备
  }

  // 在正向周期（上升沿之后）中寻找交流信号的最大值
  if (positiveEdge & (IR_AC_Signal_Current > IR_AC_Signal_Previous)) {
    IR_AC_Signal_max = IR_AC_Signal_Current;
  }

  // 在负向周期（下降沿之后）中寻找交流信号的最小值
  if (negativeEdge & (IR_AC_Signal_Current < IR_AC_Signal_Previous)) {
    IR_AC_Signal_min = IR_AC_Signal_Current;
  }

  return (beatDetected);  // 返回心跳检测结果
}

/**
 * 直流分量平均估计器 - 使用指数加权移动平均(EWMA)算法跟踪信号的直流基线
 * @param p 指向32位累加器的指针(高16位为整数部分，低16位为小数部分)
 * @param x 当前采样点的16位无符号整数输入
 * @return 估计的16位直流分量值
 */
int16_t averageDCEstimator(int32_t *p, uint16_t x) {
  // 将输入值左移15位(扩展为Q15格式定点数)
  // 减去当前估计值，得到差值
  // 右移4位相当于除以16，得到更新步长
  // 累加到累加器中完成一次权重更新
  *p += ((((long)x << 15) - *p) >> 4);

  // 返回累加器高16位作为整数部分(舍弃低16位小数)
  return (*p >> 15);
}

/**
 * 低通FIR滤波器 - 使用23阶对称系数实现信号平滑
 * @param din 当前采样点的16位有符号整数输入
 * @return 滤波后的16位有符号整数输出
 */
int16_t lowPassFIRFilter(int16_t din) {
  // 将当前输入存入循环缓冲区
  cbuf[offset] = din;

  // 初始化累加器，先处理中间系数(第11个)
  int32_t z = mul16(FIRCoeffs[11], cbuf[(offset - 11) & 0x1F]);

  // 处理对称系数部分(0-10)
  // 利用对称性同时处理正向和反向两个点，减少一半乘法运算
  for (uint8_t i = 0; i < 11; i++) {
    z += mul16(FIRCoeffs[i],
               cbuf[(offset - i) & 0x1F] +       // 正向点
                 cbuf[(offset - 22 + i) & 0x1F]  // 对称反向点
    );
  }

  // 更新缓冲区指针，通过模32运算实现循环
  offset++;
  offset %= 32;  //Wrap condition

  // 返回Q15格式结果的整数部分(右移15位)
  return (z >> 15);
}

/**
 * 16位整数乘法函数 - 执行两个16位整数乘法并返回32位结果
 * @param x 第一个16位乘数
 * @param y 第二个16位乘数
 * @return 32位乘积结果
 */
int32_t mul16(int16_t x, int16_t y) {
  // 强制转换为32位进行乘法，避免16位溢出
  return ((long)x * (long)y);
}