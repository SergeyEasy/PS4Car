#pragma once
#include <Arduino.h>

void netSetup();
void netLoop();
void webLogAdd(String msg);
int netPhoneRssi();

