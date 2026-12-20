/*
 * cutting.h - 自动网格切割路径（ESP32-S2 版）
 *
 * 流程：
 *   Z 安全高度 → θ 回 0° → Y 取放位
 *   ┌ 每个方向（θ=0° 与 θ=90°）：
 *   │  每个 Y 槽位：
 *   │    每道分层：
 *   │      Y 到槽位 → X 到起点 → Z 下刀 → X 切完整槽 → Z 抬起
 *   └ 完成 → Z 抬到安全高度
 */

#ifndef CUTTING_H
#define CUTTING_H

#include <Arduino.h>
#include "config.h"
#include "axis.h"

class Cutting {
public:
    Cutting(Axis& xAxis, Axis& yAxis, Axis& zAxis, Axis& thetaAxis);

    void init();

    bool runGrid();
    bool runParallelSet();
    bool runSingleSlot(float yOffset, float depthMM, bool secondDirection);

    int getCurrentPass() const { return _currentPass; }
    int getTotalPasses() const { return _totalPasses; }
    bool isRunning() const { return _running; }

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

    int _currentPass;
    int _totalPasses;

    int _calcPassesPerDirection();
    bool _waitForResume();
    void _safeRise();
};

#endif // CUTTING_H
