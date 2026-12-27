#pragma once
#include <Arduino.h>

void audioSetup();
void audioLoop();
void audioHorn();                 // L2: сигнал, повтор за 2 с -> голос
void audioToggleSiren();          // L1: сирена вкл/выкл
void audioVolumeStep(int step);   // +2 / -2
void audioTrackNext();
void audioTrackPrev();
void audioPauseToggle();          // удержание влево/вправо

bool audioIsDfOk();
bool audioIsMusicOn();
bool audioIsMusicPaused();
bool audioIsSirenOn();
int  audioGetVolume();
int  audioGetTrack();
