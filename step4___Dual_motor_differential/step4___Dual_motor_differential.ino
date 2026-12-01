/*
 * 任务一 · 第 4 步：双电机差速控制
 * 目的：输入车体期望速度 v 与角速度 ω，自动算出左右轮速并驱动电机。
 * 沿用任务②推导：vL = v - ωL/2, vR = v + ωL/2；r=0.0325m, L=0.12m(待测)
 * 占空比换算（空载 77rpm 对应 255）：duty = n/77*255，其中 n = v/(2πr)*60
 * 两轮占空比整体缩放到 ≤179（70%），不单独钳位，避免跑偏。
 * 兼容 Arduino-ESP32 2.x / 3.x（Wokwi 现用 3.x）。
 */
#include <Arduino.h>

const uint8_t PIN_STBY = 13;
const uint8_t PIN_PWMA = 12, PIN_AIN1 = 14, PIN_AIN2 = 27;
const uint8_t PIN_PWMB = 26, PIN_BIN1 = 25, PIN_BIN2 = 33;
const uint8_t PWM_CH_A = 0, PWM_CH_B = 1;

const float WHEEL_R   = 0.0325;   // m，轮半径
const float WHEEL_BASE = 0.12;    // m，轮距 L（W3 实测后替换）
const float RPM_AT_FULL = 77.0;   // 空载满占空比转速
const int   PWM_LIMIT = 179;      // 70% 限幅
const uint32_t PWM_FREQ = 20000;
const uint8_t  PWM_RES  = 8;

#if defined(PWM_USE_LEGACY_LEDC) || (defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR < 3))
#define PWM_LEGACY_API 1
#else
#define PWM_LEGACY_API 0
#endif

void pwmSetup(uint8_t pin, uint8_t ch) {
#if PWM_LEGACY_API
  ledcSetup(ch, PWM_FREQ, PWM_RES); ledcAttachPin(pin, ch);
#else
  (void)ch; ledcAttach(pin, PWM_FREQ, PWM_RES);
#endif
}
void pwmWriteCh(uint8_t ch, uint32_t duty) {
#if PWM_LEGACY_API
  ledcWrite(ch, duty);
#else
  ledcWrite(ch == PWM_CH_A ? PIN_PWMA : PIN_PWMB, duty);
#endif
}

void drive(int dL, int dR) {
  // 左轮
  if (dL > 0)      { digitalWrite(PIN_AIN1, HIGH); digitalWrite(PIN_AIN2, LOW); }
  else if (dL < 0) { digitalWrite(PIN_AIN1, LOW);  digitalWrite(PIN_AIN2, HIGH); }
  else             { digitalWrite(PIN_AIN1, LOW);  digitalWrite(PIN_AIN2, LOW); }
  // 右轮
  if (dR > 0)      { digitalWrite(PIN_BIN1, HIGH); digitalWrite(PIN_BIN2, LOW); }
  else if (dR < 0) { digitalWrite(PIN_BIN1, LOW);  digitalWrite(PIN_BIN2, HIGH); }
  else             { digitalWrite(PIN_BIN1, LOW);  digitalWrite(PIN_BIN2, LOW); }
  pwmWriteCh(PWM_CH_A, (uint32_t)abs(dL));
  pwmWriteCh(PWM_CH_B, (uint32_t)abs(dR));
}

// 核心：车体 (v, omega) → 两轮占空比
void setMotion(float v, float omega) {
  float vL = v - omega * WHEEL_BASE / 2.0f;
  float vR = v + omega * WHEEL_BASE / 2.0f;
  float nL = fabs(vL) / (2.0f * PI * WHEEL_R) * 60.0f;   // rpm
  float nR = fabs(vR) / (2.0f * PI * WHEEL_R) * 60.0f;
  int dL = (int)(nL / RPM_AT_FULL * 255.0f);
  int dR = (int)(nR / RPM_AT_FULL * 255.0f);
  if (vL < 0) dL = -dL;
  if (vR < 0) dR = -dR;

  // 整体缩放，保持左右比例，防止单轮饱和导致跑偏
  int peak = max(abs(dL), abs(dR));
  if (peak > PWM_LIMIT) {
    dL = (int)((long)dL * PWM_LIMIT / peak);
    dR = (int)((long)dR * PWM_LIMIT / peak);
  }
  drive(dL, dR);

  Serial.print("v="); Serial.print(v, 3);
  Serial.print(" omega="); Serial.print(omega, 3);
  Serial.print(" -> L="); Serial.print(dL);
  Serial.print(" R="); Serial.println(dR);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STBY, OUTPUT); digitalWrite(PIN_STBY, LOW);
  pinMode(PIN_AIN1, OUTPUT); pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_BIN1, OUTPUT); pinMode(PIN_BIN2, OUTPUT);
  pwmSetup(PIN_PWMA, PWM_CH_A); pwmSetup(PIN_PWMB, PWM_CH_B);
  pwmWriteCh(PWM_CH_A, 0); pwmWriteCh(PWM_CH_B, 0);
  digitalWrite(PIN_STBY, HIGH);
  Serial.println("Step4 差速控制就绪");
  Serial.println("命令：M <v> <omega>，例 M 0.10 0（直行）、M 0.10 0.5（左转）、M 0 -0.5（右转）、M 0 1.7（原地左转）");
  Serial.println("单位：v=m/s，omega=rad/s；S 停车");
}

void loop() {
  static String rx = "";
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      rx.trim();
      if (rx == "S") { drive(0, 0); Serial.println("停止"); }
      else if (rx.startsWith("M")) {
        int sp = rx.indexOf(' ');
        int sp2 = rx.indexOf(' ', sp + 1);
        if (sp > 0 && sp2 > sp) {
          float v = rx.substring(sp + 1, sp2).toFloat();
          float w = rx.substring(sp2 + 1).toFloat();
          setMotion(v, w);
        }
      }
      rx = "";
    } else if (rx.length() < 64) rx += c;
  }
}
