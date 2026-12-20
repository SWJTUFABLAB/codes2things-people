/* ============================================================
 *  ESP32-S2 Mini 简易计算器
 *  ------------------------------------------------------------
 *  供电 : 3V --[XL6009 升压到 5.0V]--> S2 Mini 的 VBUS / GND
 *  显示 : LCD1602 + PCF8574 转接板
 *         VCC=3V3  SDA=GPIO1  SCL=GPIO2     (VCC 必须 3.3V!)
 *  键盘 : 4x4 薄膜矩阵键盘
 *         行 R1~R4 = 33 / 34 / 35 / 36
 *         列 C1~C4 = 18 / 21 / 16 / 17
 *
 *  按键布局(按键盘印字):  功能:
 *     1 2 3 +             0~9       : 数字
 *     4 5 6 -             + - x /   : 四则运算
 *     7 8 9 x             =         : 等于
 *     C 0 = /             C         : 清除(AC)
 *
 *  依赖库: LiquidCrystal I2C (Frank de Brabander)
 *          Keypad            (Mark Stanley / Alexander Brevig)
 * ============================================================ */

#include <Wire.h>
#include <BitBang_LiquidCrystal_I2C.h>
#include <Keypad.h>

/* ---------------- 参数区 ---------------- */
#define LCD_ADDR   0x27      // 黑屏时改成 0x3F 再试
#define LCD_COLS   16
#define LCD_ROWS   2
#define SDA_PIN    1
#define SCL_PIN    2
#define I2C_HZ     100000

BitBang_LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', '+'},
  {'4', '5', '6', '-'},
  {'7', '8', '9', '*'},   // 键盘上印的是 x，代码里用 '*'
  {'C', '0', '=', '/'}    // C = 清除   = = 等于
};
byte rowPins[ROWS] = {33, 34, 35, 36};
byte colPins[COLS] = {18, 21, 16, 17};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

/* ---------------- 计算器状态 ---------------- */
String   entry  = "0";    // 当前正在输入/显示的数字
double   acc    = 0;      // 左操作数(已结算的结果)
char     op     = 0;      // 待执行运算符
bool     fresh  = true;   // true = 下一个数字重新输入
bool     err    = false;  // 错误状态
String   eqLine = "";     // "1 + 2 =" 这种回显
unsigned long lastKeyMs = 0;

/* ---------------- 数字 -> 字符串 ---------------- */
String numToStr(double v) {
  if (isnan(v) || isinf(v)) { err = true; return "Error"; }
  char buf[28];
  for (int p = 6; p >= 0; p--) {                  // 先试 6 位小数，太长就减少
    snprintf(buf, sizeof(buf), "%.*f", p, v);
    String s(buf);
    if (s.indexOf('.') >= 0) {
      while (s.endsWith("0")) s.remove(s.length() - 1);
      if (s.endsWith("."))    s.remove(s.length() - 1);
    }
    if (s.length() <= LCD_COLS) return s;
  }
  snprintf(buf, sizeof(buf), "%.3e", v);          // 太大/太小用科学计数
  return String(buf);
}

/* ---------------- 运算符显示 ---------------- */
String opChar(char o) {
  if (o == '*') return "x";      // 屏幕上把乘号画成 x，比 * 好看
  return String(o);
}

/* ---------------- 四则运算 ---------------- */
bool calc(char o, double a, double b, double &out) {
  switch (o) {
    case '+': out = a + b; break;
    case '-': out = a - b; break;
    case '*': out = a * b; break;
    case '/':
      if (b == 0) return false;                   // 除零
      out = a / b;
      break;
    default:  out = b;     break;
  }
  return !(isnan(out) || isinf(out));             // 溢出也算错误
}

/* ---------------- 刷新屏幕 ---------------- */
void draw() {
  String top, bot;

  if (err) {
    top = "Error";
    bot = "press C to clear";
  } else {
    if (eqLine.length() > 0)  top = eqLine;
    else if (op != 0)         top = numToStr(acc) + " " + opChar(op);
    else                      top = "";
    bot = entry;
  }

  if (top.length() > LCD_COLS) top = top.substring(top.length() - LCD_COLS);
  if (bot.length() > LCD_COLS) bot = bot.substring(bot.length() - LCD_COLS);

  char l1[LCD_COLS + 1];
  char l2[LCD_COLS + 1];
  snprintf(l1, sizeof(l1), "%-*s", LCD_COLS, top.c_str());   // 第一行左对齐
  snprintf(l2, sizeof(l2), "%*s",  LCD_COLS, bot.c_str());   // 第二行右对齐

  lcd.setCursor(0, 0); lcd.print(l1);
  lcd.setCursor(0, 1); lcd.print(l2);
}

/* ---------------- 复位 ---------------- */
void resetAll() {
  entry = "0"; acc = 0; op = 0;
  fresh = true; err = false; eqLine = "";
  draw();
}

/* ---------------- 数字键 ---------------- */
void inputDigit(char d) {
  eqLine = "";
  if (fresh) {
    entry = String(d);
    fresh = false;
  } else if (entry == "0") {
    entry = String(d);
  } else if (entry.length() < 12) {
    entry += d;
  }
}

/* ---------------- 运算符 ---------------- */
void doOperator(char o) {
  eqLine = "";
  if (op != 0 && !fresh) {                        // 连续运算，先把上一步算掉
    double r;
    if (!calc(op, acc, entry.toDouble(), r)) {
      err = true; op = 0; return;
    }
    acc = r;
  } else {
    acc = entry.toDouble();
  }
  op = o;
  entry = numToStr(acc);
  fresh = true;
}

/* ---------------- 等号 ---------------- */
void doEquals() {
  if (op == 0) return;
  double rhs = entry.toDouble();
  double r;
  if (!calc(op, acc, rhs, r)) { err = true; op = 0; eqLine = ""; return; }
  eqLine = numToStr(acc) + " " + opChar(op) + " " + numToStr(rhs) + " =";
  acc = r;
  entry = numToStr(r);
  op = 0;
  fresh = true;
}

/* ---------------- 按键回调 ---------------- */
void onKey(KeypadEvent k) {
  if (keypad.getState() != PRESSED) return;       // 长按/松开一律忽略

  unsigned long now = millis();
  if (now - lastKeyMs < 80) return;               // 防抖：80ms 内的重复触发丢掉
  lastKeyMs = now;

  char c = k;

  if (err) {                                      // 出错后只认清除键
    if (c == 'C') resetAll();
    return;
  }

  if (c >= '0' && c <= '9') { inputDigit(c); draw(); return; }

  switch (c) {
    case '+':
    case '-':
    case '*':
    case '/': doOperator(c); draw(); break;
    case '=': doEquals();    draw(); break;
    case 'C': resetAll();          break;
  }
}

/* ---------------- 初始化 ---------------- */
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);        // S2 Mini 必须自己指定 I2C 引脚
  Wire.setClock(I2C_HZ);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("ESP32-S2 Calc");
  lcd.setCursor(0, 1); lcd.print("Loading...");
  delay(800);

  Wire.beginTransmission(LCD_ADDR);    // 顺便自检屏幕在不在
  if (Wire.endTransmission() != 0) {
    Serial.printf("[I2C] 0x%02X 无应答：检查 SDA/SCL 接线，或把 LCD_ADDR 改成 0x3F\n", LCD_ADDR);
  }

  keypad.addEventListener(onKey);
  resetAll();
}

void loop() {
  keypad.getKey();   // 只负责扫描键盘，按键事件交给 onKey()
  delay(5);
}
