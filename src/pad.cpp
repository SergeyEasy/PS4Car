#include <Bluepad32.h>
#include "config.h"
#include "pad.h"
#include "motors.h"
#include "audio.h"
#include "net.h"

static ControllerPtr ctl = nullptr;

static bool prevL1 = false, prevL2 = false;
static bool prevUp = false, prevDown = false;
static bool prevLeft = false, prevRight = false;
static bool prevR1 = false;
static bool camOn = false;
static unsigned long r1LastMs = 0;
static unsigned long leftPressMs = 0, rightPressMs = 0;
static bool leftLongDone = false, rightLongDone = false;

static unsigned long lastPacketMs = 0; // время последнего пакета от пульта
static bool gapLogged = false;         // чтобы не спамить в лог каждую секунду

static void onConnected(ControllerPtr c) {
  if (ctl == nullptr) {
    ctl = c;
    lastPacketMs = millis(); // отсчёт с момента подключения
    webLogAdd("Геймпад подключён");
  }
}

static void onDisconnected(ControllerPtr c) {
  if (ctl == c) {
    ctl = nullptr;
    motorsSetSpeed(0);
    webLogAdd("Геймпад отключён — стоп");
  }
}

bool padIsConnected() { return ctl && ctl->isConnected(); }

unsigned long padPacketAge() { // мс с последнего пакета от пульта
  return padIsConnected() ? (millis() - lastPacketMs) : 0;
}

void padSetup() {
  pinMode(PIN_LED_SYS, OUTPUT);
  digitalWrite(PIN_LED_SYS, LOW);
  BP32.setup(&onConnected, &onDisconnected);
  BP32.enableVirtualDevice(false);
  // BP32.forgetBluetoothKeys(); // раскомментировать при проблемах сопряжения
}

void padLoop() {
  BP32.update();
  unsigned long now = millis();
  bool connected = padIsConnected();
  bool hasData = connected && ctl->hasData();

  if (hasData) {
    lastPacketMs = now;
    gapLogged = false; // связь вернулась — разрешаем следующее предупреждение
  }

  if (connected && lastPacketMs != 0 && !hasData &&
      now - lastPacketMs > 1000 && !gapLogged) {
    gapLogged = true;
    webLogAdd("Пульт: нет данных более 1 с");
  }

  if (!hasData) return;

  // --- Левый стик Y: газ ---
  int ay = ctl->axisY();
  if (ay <= -25)     motorsSetSpeed(map(ay, -25, -508, 70, 255));
  else if (ay >= 25) motorsSetSpeed(-map(ay, 25, 512, 70, 255));
  else               motorsSetSpeed(0);

  // --- Правый стик X: руль ---
  int rx = ctl->axisRX();
  if (rx > -25 && rx < 25) motorsSetServo(SERVO_CENTER);
  else                     motorsSetServo(map(rx, -508, 512, SERVO_MIN, SERVO_MAX));

  // --- R1: FPV камера вкл/выкл ---
  bool r1 = ctl->r1();
  if (r1 && !prevR1 && now - r1LastMs >= 200) {
    r1LastMs = now;
    camOn = !camOn;
    digitalWrite(PIN_LED_SYS, camOn ? HIGH : LOW);
    webLogAdd(camOn ? "Камера ВКЛ" : "Камера ВЫКЛ");
  }
  prevR1 = r1;

  // --- Звуковые кнопки ---
  bool l1 = ctl->l1();
  if (l1 && !prevL1) audioToggleSiren();
  prevL1 = l1;

  bool l2 = ctl->l2();
  if (l2 && !prevL2) audioHorn();
  prevL2 = l2;

  // --- D-pad ---
  uint8_t dpad = ctl->dpad();
  bool up    = dpad & DPAD_UP;
  bool down  = dpad & DPAD_DOWN;
  bool left  = dpad & DPAD_LEFT;
  bool right = dpad & DPAD_RIGHT;

  if (up && !prevUp) audioVolumeStep(+2);
  if (down && !prevDown) audioVolumeStep(-2);
  prevUp = up;
  prevDown = down;

  if (left && !prevLeft) { leftPressMs = now; leftLongDone = false; }
  if (left && !leftLongDone && now - leftPressMs >= 1000) {
    leftLongDone = true;
    audioPauseToggle();
  }
  if (!left && prevLeft && !leftLongDone && now - leftPressMs < 1000) audioTrackPrev();
  prevLeft = left;

  if (right && !prevRight) { rightPressMs = now; rightLongDone = false; }
  if (right && !rightLongDone && now - rightPressMs >= 1000) {
    rightLongDone = true;
    audioPauseToggle();
  }
  if (!right && prevRight && !rightLongDone && now - rightPressMs < 1000) audioTrackNext();
  prevRight = right;
}
