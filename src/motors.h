#pragma once
#include <Arduino.h>

void motorsSetup();
void motorsLoop();
void motorsSetSpeed(int speed); // -255..255, 0 = стоп
void motorsSetServo(int pos);   // SERVO_MIN..SERVO_MAX
int  motorsGetSpeed();
int  motorsGetServo();
