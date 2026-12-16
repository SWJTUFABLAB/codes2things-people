#ifndef ROBO_EYES_MANAGER_H
#define ROBO_EYES_MANAGER_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ============================================================
// RoboEyesManager - 0.92-inch 128x64 SSD1306 face engine
// ------------------------------------------------------------
// Design goals:
//   * Two large "hollow" white eyes. No pupils / irises.
//   * All drawing is rendered into one OLED buffer, then flushed once.
//   * Expression changes are smoothly interpolated.
//   * Triggered events always take priority over idle animation.
//   * Idle behavior feels alive: glance, think, blink, get sleepy,
//     sleep, then wake up by itself.
//   * Expressions and decorative elements are grouped for easy editing.
// ============================================================

class RoboEyesManager {
private:
  Adafruit_SSD1306 &display;

  // -------------------- Core timing --------------------
  static const uint16_t FRAME_MS = 25;          // 40 FPS
  static const uint16_t TRANSITION_MS = 380;    // expression morph
  static const uint16_t BLINK_MS = 45;          // short blink
  static const uint16_t TOUCH_COMMIT_MS = 430;  // single tap window
  static const uint16_t TOUCH_HOLD_MS = 430;

  // -------------------- Idle timing --------------------
  static const uint32_t IDLE_ACTIVE_MS = 10000;     // fresh idle
  static const uint32_t IDLE_SLEEPY_MS = 35000;     // start getting sleepy
  static const uint32_t IDLE_SLEEP_MS = 50000;      // may fall asleep
  static const uint32_t SLEEP_MIN_MS = 8000;
  static const uint32_t SLEEP_MAX_MS = 15000;

  // -------------------- 0.92" OLED face geometry --------------------
  // Main eye centers. Keep these stable; they are the face anchor.
  static constexpr float EYE_L_X = 40.0f;
  static constexpr float EYE_R_X = 88.0f;
  static constexpr float EYE_Y = 31.0f;

  enum Expression {
    // ===== 待机 / 性格 =====
    NORMAL, CALM, CURIOUS, BORED, PROUD, SUSPICIOUS, SHY, TEASE, SMUG, BLUSHY,

    // ===== 开心 / 兴奋 =====
    HAPPY, HAPPY_BIG, JOYFUL, DELIGHTED, ECSTATIC, GIGGLY, LAUGH, EXCITED, LOVE_EYES,

    // ===== 生气 / 暴躁 =====
    ANGRY, ANGRY_DEEP, ANGRY_FIRE, FURIOUS, RAGE,
    ANGRY_BOUNCE, ANGRY_SHAKE, ANGRY_SHARP, ANGRY_GLARE, ANGRY_COLD, ANGRY_EXPLOSIVE,
    AWAKE_ANNOYED,

    // ===== 伤心 / 哭泣 / 委屈 =====
    SAD, WORRIED, TEARY, CRY_SOFT, CRY, CRY_HARD, CRY_SOB, POUTY, GLOOMY,

    // ===== 惊讶 / 害怕 / 注意 =====
    SURPRISED, SURPRISED_BIG, SCARED, PANIC, LISTENING, CONFUSED,

    // ===== 触摸专属 =====
    TOUCH_WINK, TOUCH_UNEQUAL, TOUCH_CONFUSED, EMBARRASSED, TONGUE,

    // ===== 摇晃 / 眩晕 =====
    DIZZY, DIZZY_SPIRAL, SHAKE_STARS, SHAKE_VOMIT, SHAKE_RAGE, VOMIT, DISORIENTED,

    // ===== 睡眠 =====
    SLEEPY, ASLEEP, YAWN, DROOL, SLEEP_DROOL_CLOSED, SLEEP_DEEP, SLEEP_YAWN,

    // ===== 左右倾斜 =====
    TILTED_LEFT, TILTED_RIGHT
  };

  enum Mouth {
    M_NONE,
    M_TINY_SMILE,
    M_SMILE,
    M_BIG_SMILE,
    M_FLAT,
    M_FROWN,
    M_OPEN,
    M_TONGUE,
    M_WAVE,
    M_DROOL
  };

  struct FaceParams {
    float cxL, cxR, cy;
    float wL, wR, hL, hR;
    float lidL, lidR;
    float slopeL, slopeR;
    float radiusL, radiusR;
    float mouthY;
  };

  Expression current = NORMAL;
  FaceParams target = {EYE_L_X, EYE_R_X, EYE_Y, 34,34,27,27, 0,0, 0,0, 9,9, 50};
  FaceParams anim   = target;

  // -------------------- Frame/state timers --------------------
  uint32_t lastDraw = 0;
  uint32_t stateStarted = 0;
  // Explicit events have a finite lifetime, even when their expression
  // (e.g. SHY/CURIOUS/CALM) has duration() == 0 for idle use.
  uint32_t reactionUntil = 0;
  uint32_t nextIdleExpression = 0;
  uint32_t nextIdleGaze = 0;
  uint32_t idleGazeUntil = 0;
  uint32_t mouthUntil = 0;
  uint32_t nextBlink = 0;
  uint32_t blinkStarted = 0;
  uint32_t lastInteractionAt = 0;
  uint32_t sleepUntil = 0;
  uint32_t nextSnoreAt = 0; // gentle occasional snore while genuinely asleep

  // -------------------- Touch --------------------
  bool touchLatched = false;
  bool longHoldFired = false;
  bool deepHoldFired = false;
  bool sleepInterruptedTouch = false;
  uint32_t touchDownAt = 0;
  uint32_t lastTapAt = 0;
  uint32_t recentTouchAt = 0;
  uint8_t tapCount = 0;
  uint8_t touchStreak = 0;
  uint8_t lastTouchChoice = 255;
  uint8_t touchChainMode = 0;
  uint8_t queuedVoiceMood = 0; // 0:none 1:happy 2:shy 3:angry 4:sad 5:curious 6:yawn 7:vomit 8:snore 255:stop

  // -------------------- Motion priority --------------------
  uint32_t motionPriorityUntil = 0;
  uint32_t lastShakeReactionAt = 0;
  uint32_t lastTiltReactionAt = 0;
  uint32_t lastSpecialAt = 0;

  // Continuous physical tilt follow
  bool tiltTrackingActive = false;
  int8_t tiltSide = 0;
  float tiltAmount = 0.0f;

  // Sparse idle gaze. It is a one-shot glance, never a constant scan.
  bool idleGazeActive = false;

  // Expression transition.
  bool expressionTransition = false;
  uint32_t transitionStarted = 0;

  // Blink.
  bool blinking = false;

  // Decorative state.
  bool flameEnabled = false;
  bool angerMarkEnabled = false;
  bool questionEnabled = false;
  bool starsEnabled = false;
  bool sweatEnabled = false;
  bool heartsEnabled = false;
  bool showZzz = false;
  bool showTear = false;

  static constexpr float PI_F = 3.14159265359f;

  static float clampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  static int clampI(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  static float approach(float a, float b, float amount) {
    return a + (b - a) * amount;
  }

  static float easeInOut(float t) {
    t = clampF(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
  }

  static bool isAngry(Expression e) {
    switch (e) {
      case ANGRY: case ANGRY_DEEP: case ANGRY_FIRE: case FURIOUS: case RAGE:
      case ANGRY_BOUNCE: case ANGRY_SHAKE: case ANGRY_SHARP: case ANGRY_GLARE:
      case ANGRY_COLD: case ANGRY_EXPLOSIVE: case AWAKE_ANNOYED: case SHAKE_RAGE:
        return true;
      default: return false;
    }
  }

  static bool isSleep(Expression e) {
    return e == SLEEPY || e == ASLEEP || e == SLEEP_DROOL_CLOSED ||
           e == SLEEP_DEEP || e == SLEEP_YAWN;
  }

  static bool isCalmForBlink(Expression e) {
    switch (e) {
      case NORMAL: case CALM: case CURIOUS: case BORED: case PROUD:
      case SUSPICIOUS: case SHY: case TEASE: case SMUG: case BLUSHY:
      case HAPPY: case HAPPY_BIG: case JOYFUL: case DELIGHTED:
      case ECSTATIC: case GIGGLY: case LAUGH: case EXCITED: case DROOL:
      case POUTY: case LISTENING:
        return true;
      default: return false;
    }
  }

  void setTarget(float cxL, float cxR, float cy,
                 float wL, float wR, float hL, float hR,
                 float lidL, float lidR,
                 float slopeL, float slopeR,
                 float radiusL, float radiusR,
                 float mouthY = 50) {
    target = {cxL,cxR,cy,wL,wR,hL,hR,lidL,lidR,slopeL,slopeR,radiusL,radiusR,mouthY};
  }

  void clearDecor() {
    flameEnabled = false;
    angerMarkEnabled = false;
    questionEnabled = false;
    starsEnabled = false;
    sweatEnabled = false;
    heartsEnabled = false;
    showZzz = false;
    showTear = false;
    mouthUntil = 0;
  }

  void setMouth(uint32_t duration) {
    mouthUntil = duration ? millis() + duration : 0;
  }

  // ============================================================
  //                    表情分类：目标参数
  // ============================================================
  void setExpressionTarget(Expression e) {
    // Default: large symmetric hollow eyes.
    setTarget(EYE_L_X, EYE_R_X, EYE_Y, 34,34,27,27, 0,0, 0,0, 9,9, 50);

    switch (e) {
      // ---------- 待机 / 性格 ----------
      case NORMAL:      setTarget(40,88,31,34,34,27,27,0,0,0,0,9,9,50); break;
      case CALM:        setTarget(40,88,31,34,34,24,24,2,2,0,0,9,9,50); break;
      case CURIOUS:     setTarget(43,91,30,32,32,29,25,0,1,0,0,9,8,51); questionEnabled=true; break;
      case BORED:       setTarget(39,89,32,33,33,20,20,7,7,0,0,8,8,51); break;
      case PROUD:       setTarget(40,88,30,34,34,24,24,0,0,-3,3,9,9,50); break;
      case SUSPICIOUS:  setTarget(38,90,31,33,33,23,23,4,2,-2,2,9,9,51); questionEnabled=true; break;
      case SHY:         setTarget(40,88,32,31,31,21,21,5,5,0,0,8,8,51); break;
      case TEASE:       setTarget(40,88,31,38,30,25,19,0,4,0,0,9,8,51); setMouth(1500); break;
      case SMUG:        setTarget(40,88,31,37,33,20,22,6,2,-2,1,9,9,52); setMouth(1500); break;
      case BLUSHY:      setTarget(40,88,32,33,33,22,22,6,6,0,0,8,8,51); setMouth(1350); break;

      // ---------- 开心 / 兴奋 ----------
      case HAPPY:        setTarget(40,88,31,37,37,28,28,0,0,0,0,10,10,51); setMouth(1800); break;
      case HAPPY_BIG:    setTarget(40,88,30,39,39,30,30,0,0,0,0,10,10,50); heartsEnabled=true; setMouth(2100); break;
      case JOYFUL:       setTarget(40,88,29,40,40,31,31,0,0,0,0,10,10,49); heartsEnabled=true; setMouth(2200); break;
      case DELIGHTED:    setTarget(40,88,29,41,41,32,32,0,0,0,0,11,11,49); heartsEnabled=true; setMouth(2400); break;
      case ECSTATIC:     setTarget(40,88,28,42,42,33,33,0,0,0,0,11,11,48); heartsEnabled=true; setMouth(2600); break;
      case GIGGLY:       setTarget(40,88,31,36,36,18,18,14,14,0,0,9,9,51); setMouth(1450); break;
      case LAUGH:        setTarget(40,88,29,38,38,17,17,20,20,0,0,9,9,50); heartsEnabled=true; setMouth(1700); break;
      case EXCITED:      setTarget(40,88,28,39,39,20,20,10,10,0,0,9,9,49); heartsEnabled=true; setMouth(1500); break;
      case LOVE_EYES:    setTarget(40,88,31,34,34,27,27,0,0,0,0,9,9,51); heartsEnabled=true; setMouth(1800); break;

      // ---------- 生气 / 暴躁：传统双线 + 动画 ----------
      case ANGRY:         setTarget(40,88,31,37,37,20,20,0,0,0,0,9,9,52); angerMarkEnabled=true; setMouth(1200); break;
      case ANGRY_DEEP:    setTarget(40,88,31,39,39,18,18,0,0,0,0,9,9,52); angerMarkEnabled=true; setMouth(1400); break;
      case ANGRY_FIRE:    setTarget(40,88,31,40,40,16,16,0,0,0,0,10,10,52); flameEnabled=true; angerMarkEnabled=true; setMouth(1450); break;
      case FURIOUS:       setTarget(40,88,30,41,41,15,15,0,0,0,0,10,10,51); flameEnabled=true; angerMarkEnabled=true; setMouth(1600); break;
      case RAGE:          setTarget(40,88,30,42,42,14,14,0,0,0,0,10,10,51); flameEnabled=true; angerMarkEnabled=true; setMouth(1750); break;
      case ANGRY_BOUNCE:  setTarget(40,88,30,40,40,17,17,0,0,0,0,10,10,52); angerMarkEnabled=true; setMouth(1450); break;
      case ANGRY_SHAKE:   setTarget(40,88,30,41,41,16,16,0,0,0,0,10,10,52); flameEnabled=true; angerMarkEnabled=true; setMouth(1600); break;
      case ANGRY_SHARP:   setTarget(40,88,31,39,39,17,17,0,0,0,0,10,10,52); angerMarkEnabled=true; setMouth(1500); break;
      case ANGRY_GLARE:   setTarget(40,88,31,40,40,18,18,0,0,0,0,10,10,52); angerMarkEnabled=true; setMouth(1450); break;
      case ANGRY_COLD:    setTarget(40,88,31,37,37,17,17,0,0,0,0,9,9,52); angerMarkEnabled=true; break;
      case ANGRY_EXPLOSIVE:setTarget(40,88,30,43,43,15,15,0,0,0,0,10,10,51); flameEnabled=true; angerMarkEnabled=true; setMouth(1750); break;
      case AWAKE_ANNOYED: setTarget(40,88,31,39,39,18,18,0,0,0,0,9,9,52); angerMarkEnabled=true; setMouth(1250); break;

      // ---------- 伤心 / 哭泣 / 委屈 ----------
      case SAD:        setTarget(40,88,31,34,34,23,23,-2,-2,4,-4,9,9,52); showTear=true; setMouth(1500); break;
      case WORRIED:    setTarget(40,88,31,33,33,24,24,3,3,3,-3,9,9,52); questionEnabled=true; break;
      case TEARY:      setTarget(40,88,32,33,33,24,24,2,2,1,-1,8,8,52); showTear=true; setMouth(1700); break;
      case CRY_SOFT:   setTarget(40,88,32,34,34,23,23,1,1,2,-2,9,9,52); showTear=true; setMouth(1700); break;
      case CRY:        setTarget(40,88,32,33,33,21,21,2,2,3,-3,9,9,52); showTear=true; setMouth(2000); break;
      case CRY_HARD:   setTarget(40,88,32,32,32,19,19,4,4,4,-4,8,8,52); showTear=true; setMouth(2400); break;
      case CRY_SOB:    setTarget(40,88,31,31,31,17,17,6,6,5,-5,8,8,51); showTear=true; setMouth(2800); break;
      case POUTY:      setTarget(40,88,32,33,33,22,22,4,4,-2,2,8,8,52); setMouth(1800); break;
      case GLOOMY:     setTarget(40,88,33,33,33,19,19,8,8,0,0,8,8,52); showTear=true; setMouth(2000); break;

      // ---------- 惊讶 / 害怕 ----------
      case SURPRISED:     setTarget(40,88,30,41,41,35,35,0,0,0,0,10,10,50); setMouth(900); break;
      case SURPRISED_BIG: setTarget(40,88,30,45,45,39,39,0,0,0,0,11,11,49); setMouth(1050); break;
      case SCARED:        setTarget(40,88,30,38,38,32,32,1,1,0,0,10,10,50); sweatEnabled=true; setMouth(1000); break;
      case PANIC:         setTarget(40,88,30,43,43,34,34,1,1,-2,2,10,10,50); sweatEnabled=true; questionEnabled=true; setMouth(1100); break;
      case LISTENING:     setTarget(40,88,31,36,36,30,30,0,0,0,0,9,9,51); break;
      case CONFUSED:      setTarget(40,88,31,36,27,27,18,0,5,0,0,9,8,52); questionEnabled=true; setMouth(1100); break;

      // ---------- 触摸专属 ----------
      case TOUCH_WINK:    setTarget(40,88,31,35,35,27,9,0,0,0,0,9,4,51); setMouth(1100); break;
      case TOUCH_UNEQUAL: setTarget(39,89,31,40,28,31,20,0,0,0,0,10,8,51); break;
      case TOUCH_CONFUSED:setTarget(40,89,31,36,27,27,18,0,5,0,0,9,8,52); questionEnabled=true; setMouth(1050); break;
      case EMBARRASSED:   setTarget(40,88,32,32,32,21,21,6,6,0,0,8,8,51); setMouth(1250); break;
      case TONGUE:        setTarget(40,88,30,36,36,22,22,0,0,0,0,9,9,49); setMouth(1200); break;

      // ---------- 摇晃 / 眩晕 ----------
      case DIZZY:
      case DIZZY_SPIRAL:  setTarget(40,88,31,27,27,23,23,0,0,0,0,8,8,50); starsEnabled=true; break;
      case SHAKE_STARS:   setTarget(40,88,31,30,30,24,24,0,0,0,0,8,8,50); starsEnabled=true; break;
      case SHAKE_VOMIT:   setTarget(40,88,32,30,30,23,23,2,2,0,0,8,8,51); starsEnabled=true; sweatEnabled=true; setMouth(1450); break;
      case SHAKE_RAGE:    setTarget(40,88,31,39,39,17,17,0,0,0,0,9,9,52); flameEnabled=true; angerMarkEnabled=true; setMouth(1450); break;
      case VOMIT:         setTarget(40,88,32,29,29,22,22,5,5,0,0,8,8,51); starsEnabled=true; setMouth(1400); break;
      case DISORIENTED:   setTarget(41,87,32,31,35,22,27,3,0,0,0,8,9,51); starsEnabled=true; break;

      // ---------- 睡眠 ----------
      case SLEEPY:              setTarget(40,88,32,34,34,16,16,10,10,0,0,9,9,52); showZzz=true; break;
      case ASLEEP:              setTarget(40,88,34,34,34,5,5,0,0,0,0,4,4,52); showZzz=true; break;
      case YAWN:                setTarget(40,88,33,33,33,12,12,8,8,0,0,8,8,51); showZzz=true; setMouth(1200); break;
      case DROOL:               setTarget(40,88,34,34,34,6,6,0,0,0,0,4,4,52); showZzz=true; setMouth(3500); break;
      case SLEEP_DROOL_CLOSED:  setTarget(40,88,34,34,34,5,5,0,0,0,0,4,4,53); showZzz=true; setMouth(3500); break;
      case SLEEP_DEEP:          setTarget(40,88,34,34,34,4,4,0,0,0,0,3,3,52); showZzz=true; break;
      case SLEEP_YAWN:          setTarget(40,88,33,33,33,12,12,8,8,0,0,8,8,51); showZzz=true; setMouth(1100); break;

      // ---------- 左右倾斜 ----------
      case TILTED_LEFT:         setTarget(40,88,31,34,34,27,27,0,0,0,0,9,9,50); break;
      case TILTED_RIGHT:        setTarget(40,88,31,34,34,27,27,0,0,0,0,9,9,50); break;
    }
  }

  // Smoothly start a new expression and reset idle-gaze ownership.
  void applyExpression(Expression e) {
    const uint32_t now = millis();
    current = e;
    stateStarted = now;
    reactionUntil = 0;  // Idle / sleep transitions are not user reactions.
    expressionTransition = true;
    transitionStarted = now;
    idleGazeActive = false;
    clearDecor();
    setExpressionTarget(e);

    // Triggered expressions need a new blink schedule, but should not blink
    // during the reaction itself.
    nextBlink = now + random(2200, 3800);
  }

  void play(Expression e) {
    applyExpression(e);
    // Sound is keyed to the ACTUAL expression, not merely the touch event.
    // This also covers lift, shake and explicit vomiting reactions.
    queueTouchVoice(e);
    nextSnoreAt = 0;
    const uint32_t d = duration();
    reactionUntil = stateStarted + (d != 0 ? d : 2200UL);
    // After a reaction finishes, resume the living idle face promptly.
    nextIdleExpression = reactionUntil + random(2200, 4500);
    nextIdleGaze = reactionUntil + random(3500, 7200);
  }

  // ============================================================
  //                        表情时长
  // ============================================================
  uint32_t duration() const {
    switch (current) {
      case NORMAL: case CALM: case CURIOUS: case BORED: case PROUD:
      case SUSPICIOUS: case SHY: case TEASE: case SMUG: case BLUSHY:
      case ASLEEP: case SLEEP_DROOL_CLOSED: case SLEEP_DEEP:
      case TILTED_LEFT: case TILTED_RIGHT:
        return 0;
      case HAPPY: return 1600;
      case HAPPY_BIG: return 2000;
      case JOYFUL: return 2200;
      case DELIGHTED: return 2400;
      case ECSTATIC: return 2600;
      case GIGGLY: return 1450;
      case LAUGH: return 1700;
      case EXCITED: return 1500;
      case LOVE_EYES: return 1900;
      case ANGRY: return 1200;
      case ANGRY_DEEP: return 1400;
      case ANGRY_FIRE: return 1500;
      case FURIOUS: return 1650;
      case RAGE: return 1800;
      case ANGRY_BOUNCE: return 1450;
      case ANGRY_SHAKE: return 1600;
      case ANGRY_SHARP: return 1500;
      case ANGRY_GLARE: return 1450;
      case ANGRY_COLD: return 1300;
      case ANGRY_EXPLOSIVE: return 1900;
      case AWAKE_ANNOYED: return 1250;
      case SAD: return 1600;
      case WORRIED: return 1400;
      case TEARY: return 1800;
      case CRY_SOFT: return 1800;
      case CRY: return 2100;
      case CRY_HARD: return 2500;
      case CRY_SOB: return 2800;
      case POUTY: return 1800;
      case GLOOMY: return 2100;
      case SURPRISED: return 900;
      case SURPRISED_BIG: return 1100;
      case SCARED: return 1100;
      case PANIC: return 1200;
      case LISTENING: return 1000;
      case CONFUSED: return 1250;
      case TOUCH_WINK: return 1200;
      case TOUCH_UNEQUAL: return 1250;
      case TOUCH_CONFUSED: return 1200;
      case EMBARRASSED: return 1350;
      case TONGUE: return 1250;
      case DIZZY: case DIZZY_SPIRAL: return 2300;
      case SHAKE_STARS: return 1850;
      case SHAKE_VOMIT: return 1800;
      case SHAKE_RAGE: return 1500;
      case VOMIT: return 1450;
      case DISORIENTED: return 1600;
      case SLEEPY: return 4200;
      case YAWN: return 1400;
      case DROOL: return 3500;
      case SLEEP_YAWN: return 1500;
      default: return 0;
    }
  }

  // ============================================================
  //                     嘴巴 + 装饰绘制
  // ============================================================
  Mouth mouthForCurrent() const {
    switch (current) {
      case HAPPY: case HAPPY_BIG: case JOYFUL: case DELIGHTED: case ECSTATIC:
        return current == HAPPY ? M_SMILE : M_BIG_SMILE;
      case GIGGLY: case LAUGH: return M_TINY_SMILE;
      case EXCITED: return M_BIG_SMILE;
      case ANGRY: case ANGRY_DEEP: case ANGRY_FIRE: case FURIOUS: case RAGE:
      case ANGRY_BOUNCE: case ANGRY_SHAKE: case ANGRY_SHARP: case ANGRY_GLARE:
      case ANGRY_COLD: case ANGRY_EXPLOSIVE: case AWAKE_ANNOYED:
        return M_FLAT;
      case SAD: case TEARY: case CRY_SOFT: case CRY: case CRY_HARD: case CRY_SOB: case GLOOMY:
        return M_FROWN;
      case POUTY: case WORRIED: return M_WAVE;
      case SURPRISED: case SURPRISED_BIG: case SCARED: case PANIC: case SHAKE_VOMIT: case VOMIT:
        return M_OPEN;
      case TONGUE: return M_TONGUE;
      case DROOL: case SLEEP_DROOL_CLOSED: return M_DROOL;
      case YAWN: case SLEEP_YAWN: return M_OPEN;
      case TEASE: case SMUG: case BLUSHY: case EMBARRASSED: case CONFUSED: case TOUCH_CONFUSED:
        return M_SMILE;
      case LOVE_EYES: return M_TINY_SMILE;
      default: return M_NONE;
    }
  }

  void drawBigEye(float cx, float cy, float w, float h, float lid, float slope, float radius) {
    const int iw = clampI((int)roundf(w), 8, 48);
    const int ih = clampI((int)roundf(h), 4, 40);
    const int ix = clampI((int)roundf(cx - iw * 0.5f), 1, 127 - iw);
    const int iy = clampI((int)roundf(cy - ih * 0.5f), 1, 63 - ih);
    const int ir = clampI((int)roundf(radius), 2, min(ih / 2, 10));

    display.fillRoundRect(ix, iy, iw, ih, ir, SSD1306_WHITE);

    // Positive lid = upper area covered. Negative lid = lower area covered.
    if (lid > 0.5f) {
      const int cut = clampI((int)roundf(lid), 0, ih - 2);
      for (int row = 0; row < cut; ++row) {
        const int sl = (int)roundf(slope * (row / (float)max(1, cut)));
        const int x0 = clampI(ix + (sl < 0 ? -sl : 0), 0, 127);
        const int x1 = clampI(ix + iw - 1 + (sl > 0 ? -sl : 0), 0, 127);
        if (x1 >= x0) display.drawFastHLine(x0, iy + row, x1 - x0 + 1, SSD1306_BLACK);
      }
    } else if (lid < -0.5f) {
      const int cut = clampI((int)roundf(-lid), 0, ih - 2);
      display.fillRect(ix, iy + ih - cut, iw, cut + 1, SSD1306_BLACK);
    }
  }

  // Traditional angry eyes: two separate bold diagonal lines.
  // The inner ends are lower than the outer ends.
  void drawAngryEye(float cx, float cy, float w, float depth, bool leftEye, float thicknessBoost) {
    const int half = clampI((int)roundf(w * 0.46f), 7, 18);
    const int thickness = clampI(3 + (int)roundf(thicknessBoost), 3, 5);
    const int tilt = clampI((int)roundf(depth * 0.60f), 3, 8);
    const int baseY = (int)roundf(cy);

    int xOuter, xInner, yOuter, yInner;
    if (leftEye) {
      xOuter = (int)roundf(cx - half);
      xInner = (int)roundf(cx + half);
      yOuter = baseY - tilt;
      yInner = baseY + tilt;
    } else {
      xOuter = (int)roundf(cx + half);
      xInner = (int)roundf(cx - half);
      yOuter = baseY - tilt;
      yInner = baseY + tilt;
    }

    xOuter = clampI(xOuter, 2, 125);
    xInner = clampI(xInner, 2, 125);
    yOuter = clampI(yOuter, 6, 58);
    yInner = clampI(yInner, 6, 58);

    for (int d = -thickness / 2; d <= thickness / 2; ++d) {
      display.drawLine(xOuter, yOuter + d, xInner, yInner + d, SSD1306_WHITE);
    }
  }

  void drawMouth() {
    if (mouthUntil == 0 || millis() >= mouthUntil) return;

    const int cx = (int)roundf((anim.cxL + anim.cxR) * 0.5f);
    const int y = clampI((int)roundf(anim.mouthY), 44, 59);
    const Mouth m = mouthForCurrent();

    switch (m) {
      case M_TINY_SMILE:
        display.drawLine(cx - 4, y, cx - 1, y + 2, SSD1306_WHITE);
        display.drawLine(cx - 1, y + 2, cx + 1, y + 2, SSD1306_WHITE);
        display.drawLine(cx + 1, y + 2, cx + 4, y, SSD1306_WHITE);
        break;

      case M_SMILE:
        display.drawLine(cx - 6, y, cx - 3, y + 3, SSD1306_WHITE);
        display.drawLine(cx - 3, y + 3, cx + 3, y + 3, SSD1306_WHITE);
        display.drawLine(cx + 3, y + 3, cx + 6, y, SSD1306_WHITE);
        break;

      case M_BIG_SMILE:
        display.drawLine(cx - 8, y, cx - 4, y + 4, SSD1306_WHITE);
        display.drawLine(cx - 4, y + 4, cx + 4, y + 4, SSD1306_WHITE);
        display.drawLine(cx + 4, y + 4, cx + 8, y, SSD1306_WHITE);
        break;

      case M_FLAT:
        display.drawLine(cx - 6, y, cx + 6, y, SSD1306_WHITE);
        break;

      case M_FROWN:
        display.drawLine(cx - 6, y + 2, cx - 3, y, SSD1306_WHITE);
        display.drawLine(cx - 3, y, cx + 3, y, SSD1306_WHITE);
        display.drawLine(cx + 3, y, cx + 6, y + 2, SSD1306_WHITE);
        break;

      case M_OPEN:
        display.drawRoundRect(cx - 7, y, 14, 7, 2, SSD1306_WHITE);
        break;

      case M_TONGUE:
        display.drawLine(cx - 5, y, cx - 2, y + 3, SSD1306_WHITE);
        display.drawLine(cx - 2, y + 3, cx + 2, y + 3, SSD1306_WHITE);
        display.drawLine(cx + 2, y + 3, cx + 5, y, SSD1306_WHITE);
        display.drawLine(cx, y + 3, cx, y + 6, SSD1306_WHITE);
        break;

      case M_WAVE:
        // Small wave-like pout mouth for 128x64.
        for (int i = 0; i < 13; ++i) {
          const float u = i / 12.0f;
          const float yy = y + 1.4f * sinf(u * 3.0f * PI_F);
          display.drawPixel(cx - 6 + i, (int)roundf(yy), SSD1306_WHITE);
        }
        break;

      case M_DROOL:
        // Bigger sleepy/drool mouth, same visual scale as a big smile.
        display.drawLine(cx - 7, y, cx - 3, y + 4, SSD1306_WHITE);
        display.drawLine(cx - 3, y + 4, cx + 3, y + 4, SSD1306_WHITE);
        display.drawLine(cx + 3, y + 4, cx + 7, y, SSD1306_WHITE);
        break;

      default:
        break;
    }
  }

  void drawHeart(int cx, int cy) {
    display.fillCircle(cx - 2, cy, 2, SSD1306_WHITE);
    display.fillCircle(cx + 2, cy, 2, SSD1306_WHITE);
    display.fillTriangle(cx - 4, cy + 1, cx + 4, cy + 1, cx, cy + 6, SSD1306_WHITE);
  }

  void drawSpark(int cx, int cy) {
    display.drawLine(cx - 3, cy, cx + 3, cy, SSD1306_WHITE);
    display.drawLine(cx, cy - 3, cx, cy + 3, SSD1306_WHITE);
  }

  void drawQuestion(int x, int y) {
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x, y);
    display.print('?');
    display.setTextSize(1);
  }

  void drawAngerMark(int cx, int cy, float phase, int scale = 1) {
    const int p = (int)roundf(sinf(phase) * scale);
    // Pixel-friendly manga anger-vein mark in side whitespace.
    display.drawLine(cx - 5, cy - 2 + p, cx - 1, cy + p, SSD1306_WHITE);
    display.drawLine(cx - 1, cy + p, cx - 4, cy + 4 + p, SSD1306_WHITE);
    display.drawLine(cx - 1, cy + p, cx + 1, cy - 4 + p, SSD1306_WHITE);
    display.drawLine(cx + 1, cy - 4 + p, cx + 4, cy - 1 + p, SSD1306_WHITE);
    display.drawLine(cx + 4, cy - 1 + p, cx + 1, cy + p, SSD1306_WHITE);
    display.drawLine(cx + 1, cy + p, cx + 4, cy + 4 + p, SSD1306_WHITE);
  }

  void drawFlame(int cx, int cy, float phase) {
    const int bob = (int)roundf(1.5f * sinf(phase));
    display.drawLine(cx, cy + 6 + bob, cx - 4, cy + 1 + bob, SSD1306_WHITE);
    display.drawLine(cx - 4, cy + 1 + bob, cx - 2, cy - 5 + bob, SSD1306_WHITE);
    display.drawLine(cx - 2, cy - 5 + bob, cx + 1, cy - 1 + bob, SSD1306_WHITE);
    display.drawLine(cx + 1, cy - 1 + bob, cx + 4, cy - 4 + bob, SSD1306_WHITE);
    display.drawLine(cx + 4, cy - 4 + bob, cx + 3, cy + 6 + bob, SSD1306_WHITE);
  }

  void drawDroplet(int cx, int cy, int r = 2) {
    display.fillCircle(cx, cy + 1, r, SSD1306_WHITE);
    display.fillTriangle(cx, cy - r - 2, cx - r, cy + 1, cx + r, cy + 1, SSD1306_WHITE);
  }

  // Only ONE droplet. It originates at the lower-right corner of the mouth.
  void drawSingleDrool(float ageSec) {
    const int cx = (int)roundf((anim.cxL + anim.cxR) * 0.5f);
    const int x = clampI(cx + 7, 20, 120);
    const int baseY = clampI((int)roundf(anim.mouthY) + 4, 48, 56);

    // Drop travels slowly, resets, repeats. No second droplet.
    const float phase = fmodf(ageSec * 0.42f, 1.0f);
    const int travel = (int)roundf(phase * 10.0f);
    const int y = min(61, baseY + travel);

    display.drawLine(x, baseY, x, y, SSD1306_WHITE);
    drawDroplet(x, y, 2);
  }

  void drawTears(unsigned long age) {
    const float t = age * 0.001f;
    int streams = 1;
    int thickness = 1;
    if (current == CRY_HARD) { streams = 2; thickness = 2; }
    if (current == CRY_SOB) { streams = 3; thickness = 2; }

    for (int side = 0; side < 2; ++side) {
      const int eyeX = side == 0 ? (int)roundf(anim.cxL) : (int)roundf(anim.cxR);
      const int sx = eyeX + (side == 0 ? 8 : -8);
      for (int n = 0; n < streams; ++n) {
        const float speed = 0.34f + 0.08f * n;
        const float ph = fmodf(t * speed + n * 0.23f + side * 0.11f, 1.0f);
        const int y = min(61, 40 + (int)roundf(ph * 20.0f));
        drawDroplet(sx + (side == 0 ? -n : n), y, (current == CRY_SOB && n == 0) ? 3 : 2);
        if (thickness >= 2 && ph > 0.10f) {
          const int len = min(16, (int)roundf(ph * 15));
          display.fillRect(sx - 1, 40, 3, len, SSD1306_WHITE);
        }
      }
    }

    // Sobbing motion: tiny cheek marks that pulse with the crying rhythm.
    if (current == CRY_SOB) {
      const int q = (int)roundf(1.5f * sinf(t * 16.0f));
      display.drawLine(24, 52 + q, 28, 54 + q, SSD1306_WHITE);
      display.drawLine(100, 54 + q, 104, 52 + q, SSD1306_WHITE);
    }
  }

  void drawDizzySpiral(float ageSec) {
    // Larger, thicker outward spirals: no concentric circles.
    const float base = ageSec * 4.2f;
    for (int eye = 0; eye < 2; ++eye) {
      const float cx = eye == 0 ? anim.cxL : anim.cxR;
      const float cy = anim.cy;
      const float phase = base + eye * PI_F;
      float lx = cx, ly = cy;
      const int steps = 48;
      for (int i = 1; i <= steps; ++i) {
        const float u = i / (float)steps;
        const float ang = phase + u * 4.0f * PI_F;
        const float radius = 1.5f + u * 17.0f;
        const float x = cx + cosf(ang) * radius;
        const float y = cy + sinf(ang) * radius * 0.58f;
        display.drawLine((int)roundf(lx), (int)roundf(ly),
                         (int)roundf(x), (int)roundf(y), SSD1306_WHITE);
        display.drawLine((int)roundf(lx), (int)roundf(ly) + 1,
                         (int)roundf(x), (int)roundf(y) + 1, SSD1306_WHITE);
        lx = x; ly = y;
      }
    }
  }

  void drawDecor(unsigned long age) {
    const float t = age * 0.001f;

    // Zzz: small moving symbols in top-right whitespace.
    if (showZzz) {
      const int z = (int)roundf(2.0f * sinf(t * 1.4f));
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(101, 24 - z); display.print('Z');
      display.setCursor(109, 16 + z); display.print('Z');
      display.setCursor(117, 8); display.print('z');
    }

    // Questions live beside the eyes, not on top of them.
    if (questionEnabled) {
      const int qy = 18 + (int)roundf(1.5f * sinf(t * 3.0f));
      drawQuestion(110, qy);
    }

    // Shy cheeks: two circles below the eyes.
    if (current == SHY || current == BLUSHY || current == EMBARRASSED) {
      const int by = 52 + (int)roundf(0.6f * sinf(t * 2.8f));
      display.drawCircle(24, by, 3, SSD1306_WHITE);
      display.drawCircle(104, by, 3, SSD1306_WHITE);
      display.drawPixel(22, by + 2, SSD1306_WHITE);
      display.drawPixel(106, by + 2, SSD1306_WHITE);
    }

    // Hearts: bounce a few times, then settle gently.
    if (heartsEnabled || current == LOVE_EYES) {
      const float bounce = age < 2800 ? 7.0f * fabsf(sinf(t * 4.0f)) : 1.5f * fabsf(sinf(t * 1.4f));
      drawHeart(12, 13 - (int)roundf(bounce));
      if (age > 120) drawHeart(116, 16 - (int)roundf(bounce * 0.65f));
    }

    // A few sparkles for high-energy positive expressions.
    if (current == DELIGHTED || current == ECSTATIC || current == JOYFUL || current == LAUGH) {
      const int p = (int)roundf(1.5f * sinf(t * 3.2f));
      drawSpark(24, 18 + p);
      drawSpark(104, 18 - p);
    }

    // Angry decoration: intermittent, deterministic, side whitespace only.
    if (angerMarkEnabled) {
      const float ph = t * 6.5f;
      const bool showLeft = fmodf((float)(stateStarted % 1000), 500.0f) < 330.0f || current == RAGE || current == FURIOUS;
      if (showLeft) drawAngerMark(12, 15 + (int)roundf(1.2f * sinf(ph)), ph, current == RAGE ? 2 : 1);
      if (current == FURIOUS || current == RAGE || current == ANGRY_EXPLOSIVE || current == ANGRY_SHAKE) {
        drawAngerMark(116, 16 + (int)roundf(1.2f * sinf(ph + 1.1f)), ph + 1.1f, 1);
      }
    }

    if (flameEnabled) {
      // Do not draw on top of the eyes. Both flames are in the outer whitespace.
      const float ph = t * 7.0f;
      drawFlame(13, 13, ph);
      if (current == FURIOUS || current == RAGE || current == ANGRY_EXPLOSIVE || current == ANGRY_SHAKE) {
        drawFlame(115, 14, ph + 1.4f);
      }
    }

    if (current == LOVE_EYES) {
      // Replace the big-eye fill visually with two heart shapes for the special face.
      // Clear just the eye interiors and place larger hearts.
      const int xL = (int)roundf(anim.cxL);
      const int xR = (int)roundf(anim.cxR);
      const int y = (int)roundf(anim.cy);
      display.fillRoundRect(xL - 18, y - 14, 36, 28, 9, SSD1306_BLACK);
      display.fillRoundRect(xR - 18, y - 14, 36, 28, 9, SSD1306_BLACK);
      const float hop = 1.5f * sinf(t * 4.0f);
      drawHeart(xL, y + (int)roundf(hop));
      drawHeart(xR, y - (int)roundf(hop));
    }

    if (current == DIZZY_SPIRAL || current == DIZZY) {
      drawDizzySpiral(t);
    }

    if (starsEnabled && current != DIZZY_SPIRAL && current != DIZZY) {
      const float spin = t * 5.2f;
      for (int i = 0; i < 3; ++i) {
        const float a = spin + i * 2.1f;
        const int x = clampI((int)roundf(64 + cosf(a) * (36 + i * 3)), 5, 122);
        const int y = clampI((int)roundf(13 + sinf(a) * (8 + i * 2)), 4, 28);
        drawSpark(x, y);
      }
    }

    if (showTear) {
      drawTears(age);
    }

    if (current == DROOL || current == SLEEP_DROOL_CLOSED) {
      drawSingleDrool(t);
    }

    if (sweatEnabled) {
      const int y = 34 + (int)roundf(3.0f * sinf(t * 3.6f));
      drawDroplet(117, y, 2);
    }
  }

  // ============================================================
  //                         Frame rendering
  // ============================================================
  void renderFrame(unsigned long now) {
    display.clearDisplay();

    const float k = (current == NORMAL || isSleep(current)) ? 0.22f : 0.18f;
    anim.cxL = approach(anim.cxL, target.cxL, k);
    anim.cxR = approach(anim.cxR, target.cxR, k);
    anim.cy = approach(anim.cy, target.cy, k);
    anim.wL = approach(anim.wL, target.wL, k);
    anim.wR = approach(anim.wR, target.wR, k);
    anim.hL = approach(anim.hL, target.hL, k);
    anim.hR = approach(anim.hR, target.hR, k);
    anim.lidL = approach(anim.lidL, target.lidL, k);
    anim.lidR = approach(anim.lidR, target.lidR, k);
    anim.slopeL = approach(anim.slopeL, target.slopeL, k);
    anim.slopeR = approach(anim.slopeR, target.slopeR, k);
    anim.radiusL = approach(anim.radiusL, target.radiusL, k);
    anim.radiusR = approach(anim.radiusR, target.radiusR, k);
    anim.mouthY = approach(anim.mouthY, target.mouthY, k);

    const unsigned long age = now - stateStarted;
    const float t = age * 0.001f;
    const float transitionT = expressionTransition
      ? easeInOut((now - transitionStarted) / (float)TRANSITION_MS)
      : 1.0f;
    if (expressionTransition && now - transitionStarted >= TRANSITION_MS) {
      expressionTransition = false;
    }

    float bob = 0.0f;
    float xJitterL = 0.0f;
    float xJitterR = 0.0f;
    float yJitter = 0.0f;

    // Happy faces: subtle breathing motion, not jitter.
    if (current == HAPPY || current == HAPPY_BIG || current == JOYFUL ||
        current == DELIGHTED || current == ECSTATIC || current == GIGGLY ||
        current == LAUGH || current == EXCITED) {
      bob = 0.55f * sinf(t * 4.2f);
    }

    // Angry faces: intentional "shake with anger".
    if (isAngry(current)) {
      const bool strong = (current == FURIOUS || current == RAGE ||
                           current == ANGRY_BOUNCE || current == ANGRY_SHAKE ||
                           current == ANGRY_EXPLOSIVE || current == SHAKE_RAGE);
      const float ampX = strong ? 0.95f : 0.55f;
      const float ampY = strong ? 1.10f : 0.65f;
      xJitterL = ampX * sinf(t * (strong ? 21.0f : 17.0f));
      xJitterR = -ampX * sinf(t * (strong ? 21.0f : 17.0f));
      yJitter = ampY * sinf(t * (strong ? 20.0f : 16.0f));
    }

    // Crying can gently shake only at high intensity.
    if (current == CRY_HARD || current == CRY_SOB) {
      const float amp = current == CRY_SOB ? 0.8f : 0.45f;
      xJitterL += amp * sinf(t * 18.0f);
      xJitterR -= amp * sinf(t * 18.0f);
    }

    // For angry transition, morph the face from current big eyes into lines.
    const bool angryFace = isAngry(current);
    if (angryFace) {
      float depth = 5.5f;
      if (current == ANGRY) depth = 5.5f;
      else if (current == ANGRY_DEEP) depth = 6.5f;
      else if (current == ANGRY_FIRE) depth = 7.0f;
      else if (current == FURIOUS) depth = 7.5f;
      else if (current == RAGE) depth = 8.0f;
      else if (current == ANGRY_BOUNCE) depth = 7.0f;
      else if (current == ANGRY_SHAKE) depth = 7.5f;
      else if (current == ANGRY_SHARP) depth = 7.6f;
      else if (current == ANGRY_GLARE) depth = 6.4f;
      else if (current == ANGRY_COLD) depth = 6.0f;
      else if (current == ANGRY_EXPLOSIVE) depth = 8.2f;
      else if (current == AWAKE_ANNOYED) depth = 6.2f;

      if (transitionT < 1.0f) {
        // Draw a shrinking version of the old hollow eyes while the angry lines grow.
        const float sh = transitionT;
        drawBigEye(anim.cxL + xJitterL, anim.cy + yJitter, anim.wL * (1.0f - 0.35f * sh), anim.hL * (1.0f - 0.35f * sh), 0, 0, anim.radiusL);
        drawBigEye(anim.cxR + xJitterR, anim.cy + yJitter, anim.wR * (1.0f - 0.35f * sh), anim.hR * (1.0f - 0.35f * sh), 0, 0, anim.radiusR);
        drawAngryEye(anim.cxL + xJitterL, anim.cy + yJitter, anim.wL, depth, true, 1.6f * sh);
        drawAngryEye(anim.cxR + xJitterR, anim.cy + yJitter, anim.wR, depth, false, 1.6f * sh);
      } else {
        const float pulse = 0.5f + 0.8f * fabsf(sinf(t * 7.0f));
        drawAngryEye(anim.cxL + xJitterL, anim.cy + yJitter, anim.wL, depth, true, pulse);
        drawAngryEye(anim.cxR + xJitterR, anim.cy + yJitter, anim.wR, depth, false, pulse);
      }
    } else if (current == DIZZY_SPIRAL || current == DIZZY) {
      // Spiral renderer owns the eye area.
    } else if (current == LOVE_EYES) {
      // Base eye fill first; drawDecor replaces it with hearts.
      drawBigEye(anim.cxL + xJitterL, anim.cy + bob, anim.wL, anim.hL, anim.lidL, anim.slopeL, anim.radiusL);
      drawBigEye(anim.cxR + xJitterR, anim.cy + bob, anim.wR, anim.hR, anim.lidR, anim.slopeR, anim.radiusR);
    } else if (isSleep(current)) {
      // Sleep eyes: clean closed lines, breathing slowly.
      const int y = (int)roundf(anim.cy + 2 + 0.7f * sinf(t * 2.4f));
      const int len = current == SLEEP_DEEP ? 16 : 14;
      display.drawLine((int)roundf(anim.cxL) - len, y,
                       (int)roundf(anim.cxL) + len, y, SSD1306_WHITE);
      display.drawLine((int)roundf(anim.cxR) - len, y,
                       (int)roundf(anim.cxR) + len, y, SSD1306_WHITE);
    } else {
      drawBigEye(anim.cxL + xJitterL, anim.cy + bob, anim.wL, anim.hL, anim.lidL, anim.slopeL, anim.radiusL);
      drawBigEye(anim.cxR + xJitterR, anim.cy + bob, anim.wR, anim.hR, anim.lidR, anim.slopeR, anim.radiusR);
    }

    // Short blink: one line per eye, no long blackout.
    if (blinking && current != ASLEEP && current != SLEEP_DROOL_CLOSED && current != SLEEP_DEEP) {
      const float bt = (now - blinkStarted) / (float)BLINK_MS;
      if (bt < 1.0f) {
        // Black out eye area first.
        display.fillRect(18, 17, 92, 28, SSD1306_BLACK);
        const int by = 31;
        display.drawLine(27, by, 53, by, SSD1306_WHITE);
        display.drawLine(75, by, 101, by, SSD1306_WHITE);
      } else {
        blinking = false;
      }
    }

    drawDecor(age);
    drawMouth();

    // IMPORTANT: only one display() per frame -> no mouth/decor flicker.
    display.display();
  }

  void doBlink(uint32_t now) {
    if (blinking || now < nextBlink || !isCalmForBlink(current)) return;
    blinking = true;
    blinkStarted = now;
    nextBlink = now + random(2800, 5200);
  }

  // ============================================================
  //                     待机逻辑 / 状态机
  // ============================================================
  bool isIdleExpression(Expression e) const {
    switch (e) {
      case NORMAL: case CALM: case CURIOUS: case BORED: case PROUD:
      case SUSPICIOUS: case SHY: case TEASE: case SMUG: case BLUSHY:
      case HAPPY: case HAPPY_BIG: case GIGGLY: case POUTY:
        return true;
      default: return false;
    }
  }

  void chooseIdleExpression(uint32_t now) {
    static const Expression idlePool[] = {
      NORMAL, CALM, CURIOUS, BORED, PROUD, SUSPICIOUS,
      SHY, TEASE, SMUG, BLUSHY, HAPPY, HAPPY_BIG, GIGGLY,
      POUTY, NORMAL, CALM, CURIOUS
    };

    Expression pick = idlePool[random(0, sizeof(idlePool) / sizeof(idlePool[0]))];
    for (int tries = 0; tries < 4 && pick == current; ++tries) {
      pick = idlePool[random(0, sizeof(idlePool) / sizeof(idlePool[0]))];
    }
    applyExpression(pick);
    // Only audible meaningful idle emotions; normal blinks and glances stay silent.
    if (pick == HAPPY || pick == HAPPY_BIG || pick == GIGGLY || pick == POUTY) {
      queueTouchVoice(pick);
    }
    nextIdleExpression = now + random(4200, 7600);
  }

  void enterSleep(uint32_t now) {
    const int r = random(0, 5);
    if (r == 0) applyExpression(SLEEP_DEEP);
    else if (r == 1) applyExpression(SLEEP_DROOL_CLOSED);
    else if (r == 2) applyExpression(SLEEPY);
    else if (r == 3) applyExpression(SLEEP_YAWN);
    else applyExpression(ASLEEP);

    sleepUntil = now + random(SLEEP_MIN_MS, SLEEP_MAX_MS);
    if (current == ASLEEP || current == SLEEP_DEEP || current == SLEEP_DROOL_CLOSED) {
      queuedVoiceMood = 8; // snore only for actual sleeping face
      nextSnoreAt = now + random(6000, 9000);
    } else {
      queueTouchVoice(current); // yawn, rather than snore, when not yet asleep
      nextSnoreAt = 0;
    }
  }

  void wakeNaturally(uint32_t now) {
    const int r = random(0, 4);
    if (r == 0) applyExpression(SLEEPY);
    else if (r == 1) applyExpression(CURIOUS);
    else if (r == 2) applyExpression(CONFUSED);
    else applyExpression(SURPRISED);
    lastInteractionAt = now;
    nextIdleExpression = now + random(4500, 7500);
    sleepUntil = 0;
    nextSnoreAt = 0;
    queuedVoiceMood = 255; // stop any unfinished snore on natural wake-up
  }

  // One consistent expression -> audio mapping (also used by touch).
  // All categories are non-verbal emotional vocalisations, not UI beeps.
  void queueTouchVoice(Expression e) {
    if (isAngry(e)) { queuedVoiceMood = 3; return; }
    switch (e) {
      case HAPPY: case HAPPY_BIG: case JOYFUL: case DELIGHTED: case ECSTATIC:
      case GIGGLY: case LAUGH: case EXCITED: case LOVE_EYES: case TEASE: case SMUG:
      case TOUCH_WINK: case TONGUE:
        queuedVoiceMood = 1; break; // audible "ha ha / hee hee"
      case SAD: case WORRIED: case TEARY: case CRY_SOFT: case CRY:
      case CRY_HARD: case CRY_SOB: case POUTY: case GLOOMY:
        queuedVoiceMood = 4; break; // audible "woo woo"
      case SHAKE_VOMIT: case VOMIT:
        queuedVoiceMood = 7; break; // distinct gag, not a generic angry/surprise noise
      case ASLEEP: case SLEEP_DEEP: case SLEEP_DROOL_CLOSED: case DROOL:
        queuedVoiceMood = 8; break; // quiet breathing/snore
      case SLEEPY: case YAWN: case SLEEP_YAWN:
        queuedVoiceMood = 6; break; // soft yawn
      case EMBARRASSED: case SHY: case BLUSHY:
        queuedVoiceMood = 2; break; // soft shy voice
      case CURIOUS: case CONFUSED: case TOUCH_CONFUSED: case TOUCH_UNEQUAL:
      case SURPRISED: case SURPRISED_BIG: case SCARED: case PANIC:
      case LISTENING: case DIZZY: case DIZZY_SPIRAL: case SHAKE_STARS:
      case DISORIENTED:
        queuedVoiceMood = 5; break;
      default: break; // NORMAL/CALM/blink/tilt do not force a voice
    }
  }

  // ============================================================
  //                           Touch
  // ============================================================
  Expression randomTouchExpression(uint32_t now) {
    (void)now;
    const int r = random(0, 100);
    Expression pick = HAPPY;

    if (r < 12) pick = HAPPY_BIG;
    else if (r < 20) pick = DELIGHTED;
    else if (r < 28) pick = TOUCH_WINK;
    else if (r < 37) pick = TOUCH_UNEQUAL;
    else if (r < 46) pick = TOUCH_CONFUSED;
    else if (r < 54) pick = EMBARRASSED;
    else if (r < 62) pick = CURIOUS;
    else if (r < 69) pick = POUTY;
    else if (r < 75) pick = TEARY;
    else if (r < 81) pick = CRY_SOFT;
    else if (r < 86) pick = DROOL;
    else if (r < 91) pick = LOVE_EYES;
    else if (r < 96) pick = SMUG;
    else pick = BLUSHY;

    if ((uint8_t)pick == lastTouchChoice) {
      static const Expression fallback[] = {
        HAPPY_BIG, TOUCH_WINK, TOUCH_UNEQUAL, TOUCH_CONFUSED,
        EMBARRASSED, POUTY, TEARY, DROOL, LOVE_EYES, BLUSHY, CURIOUS
      };
      pick = fallback[random(0, sizeof(fallback) / sizeof(fallback[0]))];
    }
    return pick;
  }

  void commitTouch(uint32_t now) {
    if (tapCount == 0) return;

    if (recentTouchAt != 0 && now - recentTouchAt > 5000) {
      touchStreak = 0;
      touchChainMode = 0;
    }

    touchStreak = min<uint8_t>((uint8_t)(touchStreak + 1), 8);
    recentTouchAt = now;

    // Sleep has its own personality: wake-up annoyance, not happiness.
    if (isSleep(current) || sleepInterruptedTouch) {
      if (touchStreak <= 1) { play(AWAKE_ANNOYED); }
      else { play(RAGE); }
      tapCount = 0;
      lastTapAt = 0;
      sleepInterruptedTouch = false;
      return;
    }

    // After many touches, annoyance becomes more likely.
    if (touchStreak >= 5 && random(0, 100) < 65) {
      const int r = random(0, 100);
      Expression pick;
      if (r < 22) pick = ANGRY;
      else if (r < 42) pick = ANGRY_DEEP;
      else if (r < 58) pick = ANGRY_GLARE;
      else if (r < 70) pick = ANGRY_BOUNCE;
      else if (r < 80) pick = TOUCH_CONFUSED;
      else if (r < 90) pick = POUTY;
      else pick = EMBARRASSED;
      lastTouchChoice = (uint8_t)pick;
      play(pick);
      tapCount = 0;
      lastTapAt = 0;
      return;
    }

    // 1/3 of the time, create a short mini-chain. Otherwise use random response.
    if (touchChainMode == 0 && random(0, 100) < 33) {
      touchChainMode = (uint8_t)(random(0, 2) + 1);
    }

    Expression pick = NORMAL;
    if (touchChainMode != 0 && random(0, 100) < 58) {
      const uint8_t phase = (uint8_t)((touchStreak - 1) % 4);
      if (touchChainMode == 1) {
        // cute chain: happy -> heart -> confused -> pouty
        if (phase == 0) pick = HAPPY_BIG;
        else if (phase == 1) pick = LOVE_EYES;
        else if (phase == 2) pick = TOUCH_CONFUSED;
        else pick = POUTY;
      } else {
        // playful chain: shy -> wink -> unequal eyes -> happy
        if (phase == 0) pick = EMBARRASSED;
        else if (phase == 1) pick = TOUCH_WINK;
        else if (phase == 2) pick = TOUCH_UNEQUAL;
        else pick = HAPPY;
      }
    } else {
      pick = randomTouchExpression(now);
    }

    lastTouchChoice = (uint8_t)pick;
    play(pick);
    tapCount = 0;
    lastTapAt = 0;
  }

public:
  explicit RoboEyesManager(Adafruit_SSD1306 &disp) : display(disp) {}

  void begin(int screenWidth, int screenHeight, int refreshDelay) {
    (void)screenWidth;
    (void)screenHeight;
    (void)refreshDelay;
    randomSeed(micros());
    display.clearDisplay();
    anim = target;
    const uint32_t now = millis();
    stateStarted = now;
    lastInteractionAt = now;
    applyExpression(NORMAL);
    nextIdleExpression = now + random(4200, 7000);
    nextIdleGaze = now + random(9000, 16000);
    nextBlink = now + random(2200, 4200);
  }

  void scheduleBlink(uint32_t now) {
    nextBlink = now + random(2200, 4200);
    nextIdleExpression = now + random(4200, 7000);
    nextIdleGaze = now + random(9000, 16000);
  }

  void update() {
    const uint32_t now = millis();
    if (now - lastDraw < FRAME_MS) return;
    lastDraw = now;

    // ---- Finish a short tap window ----
    if (tapCount && lastTapAt && now - lastTapAt >= TOUCH_COMMIT_MS) {
      commitTouch(now);
    }

    // ---- Long touch stages ----
    if (touchLatched) {
      const uint32_t held = now - touchDownAt;
      if (!longHoldFired && tapCount == 0 && held >= 850) {
        longHoldFired = true;
        play(EXCITED);
      }
      if (!deepHoldFired && tapCount == 0 && held >= 1800) {
        deepHoldFired = true;
        play(CALM);
        queuedVoiceMood = 6; // relaxed long touch: soft yawn
      }
    }

    // ---- Natural transition from sleepy/yawn to sleeping ----
    // Old code never completed SLEEP_YAWN (a possible randomly chosen state),
    // so the OLED could remain on that pose until the next touch.
    if ((current == SLEEPY && now - stateStarted >= 4200UL) ||
        (current == SLEEP_YAWN && now - stateStarted >= duration())) {
      applyExpression(ASLEEP);
      sleepUntil = now + random(SLEEP_MIN_MS, SLEEP_MAX_MS);
      queuedVoiceMood = 8;
      nextSnoreAt = now + random(6000, 9000);
    }

    // A stationary physical tilt should not permanently disable idle/blinks.
    // The gaze animation below stays disabled during tilt to preserve tilt-follow.
    const bool eventBusy = touchLatched || tapCount > 0 || now < motionPriorityUntil;

    if (!eventBusy && (current == ASLEEP || current == SLEEP_DEEP ||
                       current == SLEEP_DROOL_CLOSED) &&
        nextSnoreAt != 0 && (int32_t)(now - nextSnoreAt) >= 0) {
      queuedVoiceMood = 8;
      nextSnoreAt = now + random(6000, 9000);
    }

    if (!eventBusy) {
      // Always finish triggered expressions on time, even in the first 10 sec
      // after a touch. Previously the fresh-idle branch held the last face.
      if (reactionUntil && (int32_t)(now - reactionUntil) >= 0 && !isSleep(current)) {
        applyExpression(NORMAL);
      }

      if (isSleep(current) && current != SLEEPY && current != SLEEP_YAWN) {
        if (sleepUntil != 0 && (int32_t)(now - sleepUntil) >= 0) {
          wakeNaturally(now);
        }
      } else if (!isSleep(current)) {
        const uint32_t idleFor = now - lastInteractionAt;

        if (idleFor < IDLE_SLEEPY_MS) {
          // Periodic calm expressions start a few seconds after any reaction,
          // rather than being held off for the full 10 sec fresh-idle period.
          if (duration() > 0 && now - stateStarted >= duration()) {
            applyExpression(NORMAL);
            nextIdleExpression = now + random(2200, 4500);
          }
          if (idleFor >= 2000UL && now >= nextIdleExpression && duration() == 0) {
            chooseIdleExpression(now);
          }
        } else if (idleFor < IDLE_SLEEP_MS) {
          if (duration() > 0 && now - stateStarted >= duration()) {
            applyExpression(NORMAL);
            nextIdleExpression = now + random(4200, 7000);
          }
          if (now >= nextIdleExpression && duration() == 0) {
            const int r = random(0, 100);
            if (r < 40) applyExpression(YAWN);
            else if (r < 70) applyExpression(SLEEPY);
            else applyExpression(CURIOUS);
            nextIdleExpression = now + random(4200, 7000);
          }
        } else {
          enterSleep(now);
        }
      }
    }

    // ---- Sparse idle gaze ----
    // A single glance every ~9-16 s; no endless left-right oscillation.
    const bool canGaze = !eventBusy && !tiltTrackingActive && !blinking && duration() == 0 &&
                         (current == NORMAL || current == CALM || current == CURIOUS ||
                          current == BORED || current == PROUD || current == SUSPICIOUS ||
                          current == SHY || current == TEASE || current == SMUG || current == BLUSHY);

    if (canGaze) {
      if (!idleGazeActive && now >= nextIdleGaze) {
        idleGazeActive = true;
        const int dir = random(0, 2) == 0 ? -1 : 1;
        const float shift = (float)random(7, 13);
        target.cxL = EYE_L_X + dir * shift;
        target.cxR = EYE_R_X + dir * shift;
        idleGazeUntil = now + random(650, 1050);
      } else if (idleGazeActive && now >= idleGazeUntil) {
        idleGazeActive = false;
        target.cxL = EYE_L_X;
        target.cxR = EYE_R_X;
        nextIdleGaze = now + random(9000, 16000);
      }
    }

    // ---- Blink ----
    if (!eventBusy && !idleGazeActive) {
      doBlink(now);
    }

    renderFrame(now);
  }

  // ============================================================
  //                       Public triggers
  // ============================================================
  uint8_t takeVoiceMood() {
    uint8_t v = queuedVoiceMood;
    queuedVoiceMood = 0;
    return v;
  }
  void isButtonPressed() {
    const uint32_t now = millis();
    lastInteractionAt = now;

    if (touchLatched) return;

    touchLatched = true;
    touchDownAt = now;
    longHoldFired = false;
    deepHoldFired = false;

    if (isSleep(current)) {
      sleepInterruptedTouch = true;
      nextSnoreAt = 0;
      play(AWAKE_ANNOYED);
    }
  }

  void touchReleased() {
    if (!touchLatched) return;
    const uint32_t now = millis();
    touchLatched = false;
    lastInteractionAt = now;

    const uint32_t held = now - touchDownAt;

    if (sleepInterruptedTouch) {
      sleepInterruptedTouch = false;
      tapCount = 0;
      lastTapAt = 0;
      return;
    }

    if (held < TOUCH_HOLD_MS && !longHoldFired) {
      tapCount = min<uint8_t>((uint8_t)(tapCount + 1), 8);
      lastTapAt = now;
    } else if (held >= TOUCH_HOLD_MS && !longHoldFired) {
      play(SLEEPY);
      tapCount = 0;
      lastTapAt = 0;
    }
  }

  void isMicTriggered() {
    const uint32_t now = millis();
    if (now - lastSpecialAt < 900) return;
    lastInteractionAt = now;
    lastSpecialAt = now;
    play(isSleep(current) ? SURPRISED : LISTENING);
  }

  void isLifted() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastSpecialAt < 700) return;
    lastSpecialAt = now;
    play(SURPRISED);
  }

  void isPutDown() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastSpecialAt < 500) return;
    lastSpecialAt = now;
    play(HAPPY);
  }

  void isShaken() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastShakeReactionAt < 1200) return;
    lastShakeReactionAt = now;

    motionPriorityUntil = now + 1800;
    tiltTrackingActive = false;
    tiltSide = 0;
    tiltAmount = 0;
    target.cxL = EYE_L_X;
    target.cxR = EYE_R_X;

    if (isSleep(current)) {
      play(SURPRISED);
      return;
    }

    const int r = random(0, 100);
    if (r < 38) play(DIZZY_SPIRAL);
    else if (r < 62) play(SHAKE_STARS);
    else if (r < 82) play(SHAKE_VOMIT);
    else play(SHAKE_RAGE);
  }

  void isTiltedLeft() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastTiltReactionAt < 180) return;
    lastTiltReactionAt = now;
    if (!touchLatched && now >= motionPriorityUntil) play(TILTED_LEFT);
  }

  void isTiltedRight() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastTiltReactionAt < 180) return;
    lastTiltReactionAt = now;
    if (!touchLatched && now >= motionPriorityUntil) play(TILTED_RIGHT);
  }

  void updateTiltFollow(float signedTiltAngle, int8_t side) {
    const uint32_t now = millis();

    if (touchLatched || tapCount > 0) return;
    if (now < motionPriorityUntil) return;

    const float a = fabsf(signedTiltAngle);
    if (side == 0 || a < 6.0f) {
      if (tiltTrackingActive) {
        tiltTrackingActive = false;
        tiltSide = 0;
        tiltAmount = 0.0f;
        target.cxL = EYE_L_X;
        target.cxR = EYE_R_X;
        if (current == TILTED_LEFT || current == TILTED_RIGHT) {
          // Keep the current face; only return the eye anchors to center.
        }
      }
      return;
    }

    const bool changedSide = !tiltTrackingActive || side != tiltSide;
    tiltTrackingActive = true;
    tiltSide = side;
    tiltAmount = clampF((a - 6.0f) / 24.0f, 0.0f, 1.0f);

    const float shift = tiltAmount * 18.0f;
    target.cxL = EYE_L_X + (side < 0 ? -shift : shift);
    target.cxR = EYE_R_X + (side < 0 ? -shift : shift);
    target.cy = EYE_Y;

    if (changedSide) {
      // Directional follow should not flash a separate full expression.
      // Keep current visual expression; only move the eye anchors.
      nextIdleGaze = now + 30000;
    }
  }

  void isVomiting() {
    const uint32_t now = millis();
    lastInteractionAt = now;
    if (now - lastSpecialAt < 900) return;
    lastSpecialAt = now;
    play(VOMIT);
  }

  void setSpecialAnimation(bool active) { (void)active; }
};

#endif
