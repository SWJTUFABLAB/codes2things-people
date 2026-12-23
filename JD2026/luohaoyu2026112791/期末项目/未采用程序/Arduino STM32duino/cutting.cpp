/*
 * cutting.cpp - 切割路径程序实现
 */

#include "cutting.h"
#include "peripherals.h"  // 水泵、主轴控制（需 include）

Cutting::Cutting(Axis& xAxis, Axis& yAxis, Axis& zAxis, Axis& thetaAxis)
    : _x(xAxis), _y(yAxis), _z(zAxis), _theta(thetaAxis),
      _running(false), _pauseRequested(false), _stopRequested(false),
      _currentPass(0), _totalPasses(0) {}

void Cutting::init() {
    _running = false;
    _pauseRequested = false;
    _stopRequested = false;
    _currentPass = 0;
    
    // 计算总 pass 数
    _totalPasses = _calcPassesPerDirection() * CUT_GRID_DIRECTIONS * CUT_GRID_LANES;
}

int Cutting::_calcPassesPerDirection() {
    if (CUT_DEPTH_PER_PASS_MM <= 0) return 1;
    int passes = (int)(CUT_TOTAL_DEPTH_MM / CUT_DEPTH_PER_PASS_MM);
    if (CUT_TOTAL_DEPTH_MM > passes * CUT_DEPTH_PER_PASS_MM) {
        passes++;  // 最后一刀补到目标深度
    }
    return max(1, passes);
}

bool Cutting::_waitForResume() {
    while (_pauseRequested && !_stopRequested && !Axis::g_estopFlag) {
        delay(50);
        // 检查串口命令...
    }
    _pauseRequested = false;
    return !_stopRequested && !Axis::g_estopFlag;
}

// ================================================================
// 执行完整网格切割
// ================================================================

bool Cutting::runGrid() {
    if (_running) return false;  // 已在运行
    _running = true;
    _pauseRequested = false;
    _stopRequested = false;
    _currentPass = 0;
    
    int passesPerDir = _calcPassesPerDirection();
    
    // 开机安全检查
    // 1. Z 先升到安全高度
    Serial.println(F("[CUT] Z → 安全高度"));
    if (!_z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST)) goto abort;
    
    // 2. θ 回零
    Serial.println(F("[CUT] θ → 0°"));
    if (!_theta.moveToAngle(0, CUT_FEED_DELAY_US_FAST)) goto abort;
    
    // 3. Y 退到安全取放位
    Serial.println(F("[CUT] Y → 取放位"));
    if (!_y.moveToMM(0, CUT_FEED_DELAY_US_FAST)) goto abort;
    
    // 4. 人工确认或自动开始
    Serial.println(F("[CUT] 准备就绪，开始切割..."));
    
    for (int dir = 0; dir < CUT_GRID_DIRECTIONS; dir++) {
        if (dir == 1) {
            // 第二方向：Z 先抬到安全高度
            Serial.println(F("[CUT] Z 抬起，准备转 90°"));
            if (!_z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST)) goto abort;
            // θ 转 90°
            Serial.println(F("[CUT] θ → 90°"));
            if (!_theta.moveToAngle(90.0f, CUT_FEED_DELAY_US_FAST)) goto abort;
            delay(500);  // 等惯性稳定
        }
        
        Serial.print(F("[CUT] === 方向 "));
        Serial.print(dir + 1);
        Serial.println(F(" ==="));
        
        for (int lane = 0; lane < CUT_GRID_LANES; lane++) {
            float yOffset = Y_LANE_OFFSETS[lane];
            // 如果 offset 为 0 且 lane > 0，说明未配置，跳过
            if (lane > 0 && Y_LANE_OFFSETS[lane] == Y_LANE_OFFSETS[lane-1] && CUT_GRID_LANES > 3) {
                // 简化处理：只走前 3 条
                if (lane >= 3) break;
            }
            
            Serial.print(F("[CUT] 槽位 Y="));
            Serial.println(yOffset, 2);
            
            for (int pass = 1; pass <= passesPerDir; pass++) {
                float currentDepth = pass * CUT_DEPTH_PER_PASS_MM;
                if (pass == passesPerDir) {
                    currentDepth = CUT_TOTAL_DEPTH_MM;  // 最后一刀精切到目标深度
                }
                
                Serial.print(F("[CUT] Pass "));
                Serial.print(pass);
                Serial.print(F("/"));
                Serial.print(passesPerDir);
                Serial.print(F("  Z切深="));
                Serial.println(currentDepth, 3);
                
                if (!runSingleSlot(yOffset, currentDepth, dir == 1)) {
                    goto abort;
                }
                
                _currentPass++;
                
                // 暂停请求
                if (_pauseRequested) {
                    Serial.println(F("[CUT] 暂停中..."));
                    if (!_waitForResume()) goto abort;
                }
            }
        }
    }
    
    // 完成：Z 抬到安全高度
    Serial.println(F("[CUT] 切割完成，Z 抬起"));
    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
    Serial.println(F("[CUT] 全部完成 ✓"));
    
    _running = false;
    return true;
    
abort:
    Serial.println(F("[CUT] 中断/错误！Z 抬起..."));
    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
    _running = false;
    return false;
}

bool Cutting::runParallelSet() {
    if (_running) return false;
    _running = true;
    _pauseRequested = false;
    _stopRequested = false;
    
    int passesPerDir = _calcPassesPerDirection();
    
    // Z 安全高度
    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
    
    for (int lane = 0; lane < CUT_GRID_LANES; lane++) {
        float yOffset = Y_LANE_OFFSETS[lane];
        for (int pass = 1; pass <= passesPerDir; pass++) {
            float depth = min(pass * CUT_DEPTH_PER_PASS_MM, CUT_TOTAL_DEPTH_MM);
            if (!runSingleSlot(yOffset, depth, false)) {
                _running = false;
                return false;
            }
        }
    }
    
    _z.moveToMM(Z_TOP_MM, CUT_FEED_DELAY_US_FAST);
    _running = false;
    return true;
}

// ================================================================
// 切单条槽的详细步骤
// ================================================================

bool Cutting::runSingleSlot(float yOffset, float depthMM, bool /*secondDirection*/) {
    // 0. Y 轴移到槽位
    float yTarget = Y_CENTER_MM + yOffset;
    Serial.print(F("  Y → "));
    Serial.println(yTarget, 2);
    if (!_y.moveToMM(yTarget, CUT_FEED_DELAY_US_FAST)) return false;
    
    // 1. X 轴移到槽起点（左端或右端）
    float xStart = X_CENTER_MM - X_HALF_MM;
    Serial.print(F("  X → 起点 "));
    Serial.println(xStart, 2);
    if (!_x.moveToMM(xStart, CUT_FEED_DELAY_US_FAST)) return false;
    
    // 2. Z 下降到切深
    // Z_TOUCH_OFFSET_MM 是对刀零点偏移：Z=0 时刀尖刚碰工件顶面
    // 切深 = Z_TOUCH_OFFSET_MM - depthMM（Z 向下为正，所以切深时 Z 值更大）
    // 注意：这里 Z 的坐标约定是回零后（最高位）Z=0，向下走 Z 增加
    float zTarget = depthMM;  // 简化：假设 Z=0 是安全高度，深度直接用
    Serial.print(F("  Z → "));
    Serial.println(zTarget, 3);
    if (!_z.moveToMM(zTarget, CUT_FEED_DELAY_US)) return false;
    
    // 3. X 轴以切割速度走完整条槽（从 xStart 到 xStart + 2*X_HALF）
    float xEnd = X_CENTER_MM + X_HALF_MM;
    Serial.print(F("  X 走刀 → "));
    Serial.println(xEnd, 2);
    if (!_x.moveToMM(xEnd, CUT_FEED_DELAY_US)) return false;
    
    // 4. Z 抬起（到安全高度或下一刀准备位）
    // 如果是同一槽位的多 pass，抬到最小安全间隙即可节省时间
    float zSafe = depthMM + 2.0;  // 抬 2mm 就够 Y 换位
    if (zSafe > Z_TOP_MM) zSafe = Z_TOP_MM;
    Serial.print(F("  Z 抬 → "));
    Serial.println(zSafe, 3);
    if (!_z.moveToMM(zSafe, CUT_FEED_DELAY_US)) return false;
    
    return true;
}
