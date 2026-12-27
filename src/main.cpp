#include <Arduino.h>
#include "config.h"
#include "net.h"
#include "audio.h"
#include "motors.h"
#include "pad.h"

void setup() {
  Serial.begin(115200);
  netSetup();     // AP + OTA + веб-статус
  audioSetup();   // DFPlayer
  motorsSetup();  // L298N + серво
  padSetup();     // Bluepad32
  webLogAdd("Готов, жду геймпад (кнопка PS)...");
}

void loop() {
  netLoop();      // веб + OTA
  padLoop();      // геймпад -> моторы/звук
  audioLoop();    // служебные таймеры, автопереход треков
  motorsLoop();   // обновление серво без дёрганий
  delay(10);
}
