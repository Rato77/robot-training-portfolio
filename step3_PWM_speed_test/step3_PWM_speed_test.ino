/*
 * 任务一 · 第 3 步：PWM 调速
 * 目的：用 LEDC 产生 PWM，通过占空比调节电机转速；含 70% 限幅（任务④结论）。
 * 引脚同 Step2。兼容 Arduino-ESP32 2.x / 3.x（Wokwi 现用 3.x）。
 *
 * LEDC 兼容层：
 *   3.x: ledcAttach(引脚,频率,位数) + ledcWrite(引脚,占空比)
 *   2.x: ledcSetup(通道,频率,位数) + ledcAttachPin(引脚,通道) + ledcWrite(通道,占空比)
 * 默认走 3.x；本地 2.x 环境若报错，在文件顶部加 #define PWM_USE_LEGACY_LEDC
 */
#include <Arduino.h>

const uint8_t PIN_STBY = 13;
const uint8_t PIN_PWMA = 12, PIN_AIN1 = 14, PIN_AIN2 = 27;
const uint8_t PIN_PWMB = 26, PIN_BIN1 = 25, PIN_BIN2 = 33;
const uint8_t PWM_CH_A = 0, PWM_CH_B = 1;
const int PWM_LIMIT = 179;          // 70% × 255，防止 TB6612 堵转过载
const uint32_t PWM_FREQ = 20000;    // 20 kHz
const uint8_t  PWM_RES  = 8;        // 8 位 → 0~255

#if defined(PWM_USE_LEGACY_LEDC) || (defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR < 3))
#define PWM_LEGACY_API 1
#else
#define PWM_LEGACY_API 0
#endif

void pwmSetup(uint8_t pin, uint8_t ch) {
#if PWM_LEGACY_API
  ledcSetup(ch, PWM_FREQ, PWM_RES);
  ledcAttachPin(pin, ch);
#else
  (void)ch;
  ledcAttach(pin, PWM_FREQ, PWM_RES);
#endif
}
void pwmWriteCh(uint8_t ch, uint32_t duty) {
#if PWM_LEGACY_API
  ledcWrite(ch, duty);
#else
  ledcWrite(ch == PWM_CH_A ? PIN_PWMA : PIN_PWMB, duty);
#endif
}

// speed: -255~255，正数正转、负数反转、0 停止；内部统一限幅
void setMotor(uint8_t ch, uint8_t in1, uint8_t in2, int speed) {
  speed = constrain(speed, -PWM_LIMIT, PWM_LIMIT);
  if (speed > 0)      { digitalWrite(in1, HIGH); digitalWrite(in2, LOW); }
  else if (speed < 0) { digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); }
  else                { digitalWrite(in1, LOW);  digitalWrite(in2, LOW); }
  pwmWriteCh(ch, (uint32_t)abs(speed));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STBY, OUTPUT); digitalWrite(PIN_STBY, LOW);
  pinMode(PIN_AIN1, OUTPUT); pinMode(PIN_AIN2, OUTPUT);
  pinMode(PIN_BIN1, OUTPUT); pinMode(PIN_BIN2, OUTPUT);
  pwmSetup(PIN_PWMA, PWM_CH_A);
  pwmSetup(PIN_PWMB, PWM_CH_B);
  pwmWriteCh(PWM_CH_A, 0); pwmWriteCh(PWM_CH_B, 0);
  digitalWrite(PIN_STBY, HIGH);
  Serial.println("Step3 PWM 调速就绪（限幅 179 = 70%）");
  Serial.println("命令格式：L<数值> R<数值>，例 L120 R-80；S 停车");
  Serial.println("数值范围 -255~255，超过 179 自动限幅");
}

void loop() {
  while (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "S") {
      setMotor(PWM_CH_A, PIN_AIN1, PIN_AIN2, 0);
      setMotor(PWM_CH_B, PIN_BIN1, PIN_BIN2, 0);
      Serial.println("停止");
      continue;
    }
    char side = cmd.charAt(0);
    int val = cmd.substring(1).toInt();
    if (side == 'L') {
      setMotor(PWM_CH_A, PIN_AIN1, PIN_AIN2, val);
      Serial.print("左轮占空比 = "); Serial.println(constrain(val, -PWM_LIMIT, PWM_LIMIT));
    } else if (side == 'R') {
      setMotor(PWM_CH_B, PIN_BIN1, PIN_BIN2, val);
      Serial.print("右轮占空比 = "); Serial.println(constrain(val, -PWM_LIMIT, PWM_LIMIT));
    }
  }
}
