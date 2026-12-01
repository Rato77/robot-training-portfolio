/*
 * 任务一 · 第 2 步：左右电机正反转控制（TB6612FNG）
 * 目的：只验证方向逻辑，不涉及调速。先让每个轮子能单独正转/反转/停止。
 * 引脚沿用系统说明文档 §五 与安全逻辑固件：
 *   STBY=13；PWMA=12, AIN1=14, AIN2=27；PWMB=26, BIN1=25, BIN2=33
 * 真值表（TB6612 每路）：
 *   IN1=1 IN2=0 → 正转；IN1=0 IN2=1 → 反转；IN1=IN2 → 短路刹车/停止
 * STBY=1 退出待机；STBY=0 待机（电机断电）。
 */
#include <Arduino.h>

const uint8_t PIN_STBY = 13;
const uint8_t PIN_PWMA = 12, PIN_AIN1 = 14, PIN_AIN2 = 27;
const uint8_t PIN_PWMB = 26, PIN_BIN1 = 25, PIN_BIN2 = 33;

// dir: +1 正转 / -1 反转 / 0 停止
void setDir(uint8_t in1, uint8_t in2, int dir) {
  if (dir > 0)      { digitalWrite(in1, HIGH); digitalWrite(in2, LOW); }
  else if (dir < 0) { digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); }
  else              { digitalWrite(in1, LOW);  digitalWrite(in2, LOW); }  // 短路刹车（停车）
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STBY, OUTPUT); digitalWrite(PIN_STBY, LOW);   // 先待机，安全
  pinMode(PIN_PWMA, OUTPUT); pinMode(PIN_AIN1, OUTPUT); pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_PWMB, OUTPUT); pinMode(PIN_BIN1, OUTPUT); pinMode(PIN_BIN2, OUTPUT);

  // 本步只测方向：给 PWM 引脚固定高电平（满占空比），下一步再学调速
  digitalWrite(PIN_PWMA, HIGH);
  digitalWrite(PIN_PWMB, HIGH);
  setDir(PIN_AIN1, PIN_AIN2, 0);
  setDir(PIN_BIN1, PIN_BIN2, 0);

  digitalWrite(PIN_STBY, HIGH);   // 退出待机
  Serial.println("Step2 正反转测试就绪");
  Serial.println("命令：L+ 左正转 | L- 左反转 | R+ 右正转 | R- 右反转 | S 停车");
}

void loop() {
  while (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "L+")      { setDir(PIN_AIN1, PIN_AIN2, +1); Serial.println("左轮 正转"); }
    else if (cmd == "L-") { setDir(PIN_AIN1, PIN_AIN2, -1); Serial.println("左轮 反转"); }
    else if (cmd == "R+") { setDir(PIN_BIN1, PIN_BIN2, +1); Serial.println("右轮 正转"); }
    else if (cmd == "R-") { setDir(PIN_BIN1, PIN_BIN2, -1); Serial.println("右轮 反转"); }
    else if (cmd == "S")  { setDir(PIN_AIN1, PIN_AIN2, 0); setDir(PIN_BIN1, PIN_BIN2, 0); Serial.println("停止"); }
  }
}
