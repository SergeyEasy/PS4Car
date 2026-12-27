#pragma once

// ===== Точка доступа =====
#define AP_SSID "mashinka"
#define AP_PASS "12345678"

// ===== DFPlayer (UART2, по v11) =====
#define DF_RX_PIN 16   // RX ESP <- TX DFPlayer (напрямую)
#define DF_TX_PIN 17   // TX ESP -> RX DFPlayer (через 1 кОм)
#define DF_BUSY_PIN 18 // LOW = играет

// ===== FPV RunCam Phoenix + TX800 + LED от ключа AO3401 + BC337 =====
#define PIN_LED_SYS 2  // R1: бортовой LED + ключ камеры FPV (переключение R1)

// ===== Моторы (L298N) =====
// ВНИМАНИЕ: в старом коде IN3/IN4 были на 16/17 — теперь там DFPlayer.
#define PIN_MOTOR_IN3 26
#define PIN_MOTOR_IN4 27
#define PIN_MOTOR_ENB 13

// ===== Серво (руль) =====
#define PIN_SERVO 25
#define SERVO_CENTER 94
#define SERVO_MIN 60
#define SERVO_MAX 130

// ===== Прочие пины (задел на будущие этапы) =====
//#define PIN_WS_DIN 23  // резерв: лента WS2812B (этап света)

// ===== Треки (та же карта, что на стенде) =====
// /ADVERT/0001 — сигнал, 0002 — голос, 0003 — сирена
// /mp3/0001 ... 0006 — музыка
#define ADVERT_SIGNAL 1
#define ADVERT_VOICE 2
#define TR_SIREN 3
#define TR_MUSIC_FIRST 1
#define TR_ADVERT_TOTAL 3

// ===== Звук =====
#define VOL_DEFAULT 20
#define VOL_MIN 0
#define VOL_MAX 30
