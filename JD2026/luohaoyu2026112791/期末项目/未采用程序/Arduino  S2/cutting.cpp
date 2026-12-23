/*
 * cutting.cpp - 自动网格切割路径实现（ESP32-S2 版）
 */

#include "cutting.h"

Cutting::Cutting(Axis& xAxis, Axis& yAxis, Axis& zAxis, Axis& thetaAxis)
    : _x(xAxis), _y(yAxis), _z(zAxis), _theta(thetaAxis),
      _running(false), _pauseRequested(false), _stopRequested(false),
      _currentPass(0), _totalPasses(0) {}

void Cutting::init() {
    _running = false;
    _pauseRequested = false;
    _stopRequested = false;
    _currentPass = 0;
    _totalPasses = _calcPassesPerDirection() * CUT_GRID_DIRECTIONS * CUT_GRID_LANES;
}

int Cutting::_calcPassesPerDirection() {
    if (CUT_DEPTH_PER_PASS_MM <= 0) return 1;
    int passes = (int)(CUT_TOTAL_DEPTH_MM / CUT_DEPTH_PER_PASS_MM);
    if (CUT_TOTAL_DEPTH_MM > passes * CUT_DEPTH_PER_PASS_MM) passes++;
    return max(1, passes);
}

void Cutting::_safeRise() {
    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
}

bool Cutting::_waitForResume() {
    while (_pauseRequested && !_stopRequested && !Axis::g_estopFlag) {
        delay(50);
    }
    _pauseRequested = false;
    return !_stopRequested && !Axis::g_estopFlag;
}

// ================================================================
// 完整网格切割
// ================================================================
bool Cutting::runGrid() {
    if (_running) return false;
    _running = true;
    _pauseRequested = false;
    _stopRequested = false;
    _currentPass = 0;

    int passesPerDir = _calcPassesPerDirection();

    Serial.println(F("[CUT] Z → 安全高度"));
    if (!_z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST)) goto abort;

    Serial.println(F("[CUT] θ → 0°"));
    if (!_theta.moveToAngle(0, CUT_FEED_DELAY_US_FAST)) goto abort;

    Serial.println(F("[CUT] Y → 取放位"));
    if (!_y.moveToMM(0, CUT_FEED_DELAY_US_FAST)) goto abort;

    Serial.println(F("[CUT] 准备就绪，开始切割"));

    for (int dir = 0; dir < CUT_GRID_DIRECTIONS; dir++) {
        if (dir == 1) {
            Serial.println(F("[CUT] Z 抬起，准备转 90°"));
            if (!_z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST)) goto abort;
            Serial.println(F("[CUT] θ → 90°"));
            if (!_theta.moveToAngle(90.0f, CUT_FEED_DELAY_US_FAST)) goto abort;
            delay(500);
        }

        Serial.print(F("[CUT] === 方向 ")); Serial.print(dir + 1);
        Serial.println(F(" ==="));

        int laneCount = min((int)CUT_GRID_LANES, 5);
        for (int lane = 0; lane < laneCount; lane++) {
            float yOffset = Y_LANE_OFFSETS[lane];
            Serial.print(F("[CUT] 槽位 Y=")); Serial.println(yOffset, 2);

            for (int pass = 1; pass <= passesPerDir; pass++) {
                float depth = pass * CUT_DEPTH_PER_PASS_MM;
                if (pass == passesPerDir) depth = CUT_TOTAL_DEPTH_MM;

                Serial.print(F("[CUT] Pass ")); Serial.print(pass);
                Serial.print('/'); Serial.print(passesPerDir);
                Serial.print(F("  Z切深=")); Serial.println(depth, 3);

                if (!runSingleSlot(yOffset, depth, dir == 1)) goto abort;
                _currentPass++;

                if (_pauseRequested) {
                    Serial.println(F("[CUT] 暂停中..."));
                    if (!_waitForResume()) goto abort;
                }
            }
        }
    }

    Serial.println(F("[CUT] 切割完成，Z 抬起"));
    _safeRise();
    _running = false;
    return true;

abort:
    Serial.println(F("[CUT] 中断/错误！Z 抬起"));
    _safeRise();
    _running = false;
    return false;
}

bool Cutting::runParallelSet() {
    if (_running) return false;
    _running = true;
    _pauseRequested = false;
    _stopRequested = false;

    int passesPerDir = _calcPassesPerDirection();

    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);

    int laneCount = min((int)CUT_GRID_LANES, 5);
    for (int lane = 0; lane < laneCount; lane++) {
        float yOffset = Y_LANE_OFFSETS[lane];
        for (int pass = 1; pass <= passesPerDir; pass++) {
            float depth = min(pass * CUT_DEPTH_PER_PASS_MM, CUT_TOTAL_DEPTH_MM);
            if (!runSingleSlot(yOffset, depth, false)) {
                _safeRise();
                _running = false;
                return false;
            }
        }
    }

    _safeRise();
    _running = false;
    return true;
}

// ================================================================
// 单条槽
// ================================================================
bool Cutting::runSingleSlot(float yOffset, float depthMM, bool /*secondDirection*/) {
    float yTarget = Y_CENTER_MM + yOffset;
    Serial.print(F("  Y → ")); Serial.println(yTarget, 2);
    if (!_y.moveToMM(yTarget, CUT_FEED_DELAY_US_FAST)) return false;

    float xStart = X_CENTER_MM - X_HALF_MM;
    Serial.print(F("  X → 起点 ")); Serial.println(xStart, 2);
    if (!_x.moveToMM(xStart, CUT_FEED_DELAY_US_FAST)) return false;

    // Z 坐标约定：Z 越小越靠上，越大越靠近工件。
    // Z_TOUCH_MM 为对刀得到的"刀尖刚触工件顶面"位置；
    // 实际刀位 = 对刀点 + 本道切深。须先回零并实测 Z_TOUCH_MM。
    float zTarget = Z_TOUCH_MM + depthMM;
    Serial.print(F("  Z 下刀 → ")); Serial.println(zTarget, 3);
    if (!_z.moveToMM(zTarget, CUT_FEED_DELAY_US)) return false;

    float xEnd = X_CENTER_MM + X_HALF_MM;
    Serial.print(F("  X 走刀 → ")); Serial.println(xEnd, 2);
    if (!_x.moveToMM(xEnd, CUT_FEED_DELAY_US)) return false;

    // 抬刀 2mm 再换槽（Z 值减小 = 向上），但不超过安全高度
    float zSafe = zTarget - 2.0f;
    if (zSafe < Z_TOP_MM) zSafe = Z_TOP_MM;
    Serial.print(F("  Z 抬 → ")); Serial.println(zSafe, 3);
    if (!_z.moveToMM(zSafe, CUT_FEED_DELAY_US)) return false;

    return true;
}
