#include <Arduino.h>
#include "DFRobotDFPlayerMini.h"
#include "config.h"
#include "audio.h"
#include "net.h"

static HardwareSerial dfSerial(2);
static DFRobotDFPlayerMini df;
static bool dfOk = false;

static int volume = VOL_DEFAULT;
static int currentTrack = TR_MUSIC_FIRST;
static int musicTotal = 6; // запасное значение до чтения счётчика
static bool musicOn = false, musicPaused = false, sirenOn = false;
static bool serviceActive = false;
static unsigned long serviceStart = 0;
static unsigned long hornTime = 0;
static unsigned long sirenStart = 0; // для зацикливания сирены
static bool busWasLow = false;

static void playMusicTrack(int track) {
  if (track < TR_MUSIC_FIRST || track > musicTotal + TR_MUSIC_FIRST - 1) return;
  if (sirenOn) { df.stopAdvertise(); df.start(); sirenOn = false; }
  df.playMp3Folder(track);
  musicOn = true;
  musicPaused = false;
  busWasLow = false;
}

static int nextTrack() {
  currentTrack = (currentTrack >= musicTotal + TR_MUSIC_FIRST - 1) ? TR_MUSIC_FIRST : currentTrack + 1;
  return currentTrack;
}

static int prevTrack() {
  currentTrack = (currentTrack <= TR_MUSIC_FIRST) ? musicTotal + TR_MUSIC_FIRST - 1 : currentTrack - 1;
  return currentTrack;
}

// Служебный звук через advertise: плеер сам ставит музыку на паузу
// и потом возвращает её на то же место
static void playService(int advertTrack) {
  if (sirenOn) { df.stopAdvertise(); df.start(); sirenOn = false; }
  df.advertise(advertTrack);
  serviceActive = true;
  serviceStart = millis();
}

static void stopSirenAndResume() {
  df.stopAdvertise();
  sirenOn = false;
  busWasLow = false;
  if (musicOn && !musicPaused) {
    df.start();
    webLogAdd("Сирена ВЫКЛ, музыка продолжается");
  } else {
    webLogAdd("Сирена ВЫКЛ");
  }
}

void audioSetup() {
  pinMode(DF_BUSY_PIN, INPUT);
  dfSerial.begin(9600, SERIAL_8N1, DF_RX_PIN, DF_TX_PIN);
  delay(1000);
  dfOk = df.begin(dfSerial);
  if (dfOk) {
    df.volume(volume);
    int n = df.readFileCounts();
    if (n >= TR_ADVERT_TOTAL + TR_MUSIC_FIRST) {
      musicTotal = n - TR_ADVERT_TOTAL - (TR_MUSIC_FIRST - 1);
      webLogAdd("На карте файлов: " + String(n) + ", музыкальных: " + String(musicTotal));
    } else {
      webLogAdd("Счётчик не прочитан, музыкальных: " + String(musicTotal));
    }
  } else {
    webLogAdd("DFPlayer: НЕ ОТВЕЧАЕТ");
  }
}

void audioLoop() {
  if (!dfOk) return;

  // Служебный звук кончился? Возвращаем музыку на то же место
  if (serviceActive && millis() - serviceStart > 300 && digitalRead(DF_BUSY_PIN) == HIGH) {
    serviceActive = false;
    df.stopAdvertise();
    busWasLow = false;
    webLogAdd("Служебный звук кончился, музыка продолжается");
  }
  // страховка по таймауту
  if (serviceActive && millis() - serviceStart > 20000) {
    serviceActive = false;
    df.stopAdvertise();
    busWasLow = false;
    webLogAdd("Служебный звук кончился (по таймауту)");
  }

  // Сирена играет по кругу: закончилась — запускаем заново.
  // Музыка в это время на паузе, так что BUS HIGH = сирена закончилась.
  if (sirenOn && millis() - sirenStart > 500 && digitalRead(DF_BUSY_PIN) == HIGH) {
    df.advertise(TR_SIREN);
    sirenStart = millis();
  }

  // Автопереход на следующий трек
  bool busLow = (digitalRead(DF_BUSY_PIN) == LOW);
  if (musicOn && !musicPaused && !sirenOn && !serviceActive) {
    if (busLow) {
      busWasLow = true;
    } else if (busWasLow) {
      busWasLow = false;
      playMusicTrack(nextTrack());
      webLogAdd("Трек кончился, играем: " + String(currentTrack));
    }
  }
}

void audioHorn() {
  unsigned long now = millis();
  if (hornTime != 0 && (now - hornTime) < 2000) {
    playService(ADVERT_VOICE);
    webLogAdd("Голос: разойдитесь, едет полиция");
    hornTime = 0;
  } else {
    playService(ADVERT_SIGNAL);
    webLogAdd("Сигнал");
    hornTime = now;
  }
}

void audioToggleSiren() {
  if (!dfOk) return;
  if (!sirenOn) {
    if (serviceActive) serviceActive = false;
    if (musicOn && !musicPaused) df.pause();
    df.advertise(TR_SIREN);
    sirenOn = true;
    sirenStart = millis();
    webLogAdd("Сирена ВКЛ");
  } else {
    stopSirenAndResume();
  }
}

void audioVolumeStep(int step) {
  if (!dfOk) return;
  volume += step;
  if (volume > VOL_MAX) volume = VOL_MAX;
  if (volume < VOL_MIN) volume = VOL_MIN;
  df.volume(volume);
  webLogAdd("Громкость: " + String(volume));
}

void audioTrackNext() {
  if (!dfOk) return;
  playMusicTrack(nextTrack());
  webLogAdd("Трек: " + String(currentTrack));
}

void audioTrackPrev() {
  if (!dfOk) return;
  playMusicTrack(prevTrack());
  webLogAdd("Трек: " + String(currentTrack));
}

void audioPauseToggle() {
  if (!dfOk || !musicOn || sirenOn || serviceActive) return;
  if (!musicPaused) {
    df.pause();
    musicPaused = true;
    webLogAdd("Пауза");
  } else {
    df.start();
    musicPaused = false;
    busWasLow = false;
    webLogAdd("Продолжаем");
  }
}

bool audioIsDfOk()        { return dfOk; }
bool audioIsMusicOn()     { return musicOn; }
bool audioIsMusicPaused() { return musicPaused; }
bool audioIsSirenOn()     { return sirenOn; }
int  audioGetVolume()     { return volume; }
int  audioGetTrack()      { return currentTrack; }
