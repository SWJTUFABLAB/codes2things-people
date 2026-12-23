/*
 * cutting.h - 切割路径程序
 * 
 * 自动生成和执行网格切割路径
 * 流程：Z 安全高度 → θ 回零 → Y 到槽位 → Z 下降 → X 走刀 → 重复
 *       → θ 转 90° → 第二方向重复
 */

#ifndef CUTTING_H
#define CUTTING_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"

class Cutting {
public:
    Cutting(Axis& xAxis, Axis& yAxis, Axis& zAxis, Axis& thetaAxis);
    
    // 初始化
    void init();
    
    // ========== 自动切割程序 ==========
    
    // 执行完整网格切割
    // 返回：true = 完成, false = 被中断
    bool runGrid();
    
    // 只切一组平行槽
    bool runParallelSet();
    
    // 手动切单条槽（调试用）
    bool runSingleSlot(float yOffset, float depthMM, bool secondDirection);
    
    // ========== 状态查询 ==========
    
    int getCurrentPass() const { return _currentPass; }
    int getTotalPasses() const { return _totalPasses; }
    bool isRunning() const { return _running; }
    
    // ========== 暂停/恢复 ==========
    
    void requestPause() { _pauseRequested = true; }
    void requestStop() { _stopRequested = true; }
    void resume() { _pauseRequested = false; }

private:
    Axis& _x;
    Axis& _y;
    Axis& _z;
    Axis& _theta;
    
    bool _running;
    bool _pauseRequested;
    bool _stopRequested;
    
    int _currentPass;     // 当前第几道
    int _totalPasses;     // 总道数
    
    // 单方向总切深需要 pass 数
    int _calcPassesPerDirection();
    
    // 等用户继续
    bool _waitForResume();
};

#endif // CUTTING_H
