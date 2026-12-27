#include <ESP32Servo.h>
#include "config.h"
#include "motors.h"
#include "net.h"

static Servo servo;
static int curSpeed = 0;          // -255..255
static int curServo = SERVO_CENTER;
static int lastServoWritten = -999;

void motorsSetup() {
  pinMode(PIN_MOTOR_IN3, OUTPUT);
  pinMode(PIN_MOTOR_IN4, OUTPUT);
  pinMode(PIN_MOTOR_ENB, OUTPUT);
  digitalWrite(PIN_MOTOR_IN3, LOW);
  digitalWrite(PIN_MOTOR_IN4, LOW);
  analogWrite(PIN_MOTOR_ENB, 0);
  servo.attach(PIN_SERVO);
  servo.write(SERVO_CENTER);
  webLogAdd("Моторы и серво готовы");
}

void motorsSetSpeed(int speed) {
  if (speed > 255) speed = 255;
  if (speed < -255) speed = -255;
  if (speed == curSpeed) return;
  curSpeed = speed;
  if (speed > 0) {
    digitalWrite(PIN_MOTOR_IN3, HIGH);
    digitalWrite(PIN_MOTOR_IN4, LOW);
  } else if (speed < 0) {
    digitalWrite(PIN_MOTOR_IN3, LOW);
    digitalWrite(PIN_MOTOR_IN4, HIGH);
  } else {
    digitalWrite(PIN_MOTOR_IN3, LOW);
    digitalWrite(PIN_MOTOR_IN4, LOW);
  }
  analogWrite(PIN_MOTOR_ENB, abs(speed));
}

void motorsSetServo(int pos) {
  if (pos < SERVO_MIN) pos = SERVO_MIN;
  if (pos > SERVO_MAX) pos = SERVO_MAX;
  if (pos == curServo) return;
  curServo = pos;
}

void motorsLoop() {
  if (curServo != lastServoWritten) {
    servo.write(curServo);
    lastServoWritten = curServo;
  }
}

int motorsGetSpeed() { return curSpeed; }
int motorsGetServo() { return curServo; }
