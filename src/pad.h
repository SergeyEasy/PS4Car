#pragma once
#include <Arduino.h>

void padSetup();
void padLoop();
bool padIsConnected();
unsigned long padPacketAge(); // мс с последнего пакета от пульта

