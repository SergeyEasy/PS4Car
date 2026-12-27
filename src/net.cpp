#include <WiFi.h>
#include <WebServer.h>
#include <ElegantOTA.h>
#include <esp_wifi.h>
#include "config.h"
#include "net.h"
#include "audio.h"
#include "motors.h"
#include "pad.h"

static WebServer server(80);
static const int LOG_LINES = 8;
static String logBuf[LOG_LINES];
static int logPos = 0;

void webLogAdd(String msg) {
  Serial.println(msg);
  logBuf[logPos] = msg;
  logPos = (logPos + 1) % LOG_LINES;
}

// --- Диагностика связи ---

// Уровень сигнала телефона в нашей точке доступа.
// WiFi.RSSI() не годится: он работает только в режиме клиента,
// а мы — точка доступа.
int netPhoneRssi() {
  wifi_sta_list_t list;
  if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return 0;
  if (list.num == 0) return 0;
  return list.sta[0].rssi; // клиент у нас один — телефон
}

// Строка для страницы: Wi-Fi и пульт
static String rssiLine() {
  int rssi = netPhoneRssi();
  String verdict = "";
  if (rssi == 0)      verdict = "нет клиента";
  else if (rssi > -55) verdict = "отлично";
  else if (rssi > -67) verdict = "хорошо";
  else if (rssi > -75) verdict = "приемлемо";
  else                verdict = "слабо";

  String s = "<b>Wi-Fi:</b> ";
  s += (rssi == 0) ? verdict : String(rssi) + " dBm (" + verdict + ")";
  s += " &nbsp;|&nbsp; <b>Пульт:</b> ";
  if (!padIsConnected()) {
    s += "не подключён";
  } else {
    unsigned long age = padPacketAge();
    if (age < 500) s += "связь живая";
    else           s += "нет пакетов " + String(age) + " мс";
  }
  return s;
}

// Проверка слабого сигнала раз в 5 с — одно предупреждение,
// пока связь не восстановится
static unsigned long rssiCheckMs = 0;
static bool rssiLowLogged = false;

static void netCheckRssi() {
  unsigned long now = millis();
  if (now - rssiCheckMs < 5000) return;
  rssiCheckMs = now;
  int rssi = netPhoneRssi();
  if (rssi == 0) return;
  if (rssi < -75 && !rssiLowLogged) {
    webLogAdd("Слабый сигнал Wi-Fi: " + String(rssi) + " dBm");
    rssiLowLogged = true;
  } else if (rssi > -67) {
    rssiLowLogged = false;
  }
}

// --- Страница статуса ---

static String buildStatusPage() {
  String page = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  page += "<meta http-equiv='refresh' content='2'>";
  page += "<title>Машинка — статус</title></head>";
  page += "<body style='font-family:sans-serif; text-align:center; margin-top:30px'>";
  page += "<h2>&#128666; Машинка</h2><div style='font-size:20px; line-height:1.8'>";

  page += "<b>Геймпад:</b> " + String(padIsConnected() ? "&#9989; подключён" : "&#10060; нет") + "<br>";
  page += "<b>DFPlayer:</b> " + String(audioIsDfOk() ? "OK" : "не отвечает") + "<br>";
  page += "<b>Музыка:</b> ";
  if (!audioIsMusicOn()) page += "выкл";
  else if (audioIsMusicPaused()) page += "пауза";
  else page += "играет";
  page += "<br><b>Трек:</b> " + String(audioGetTrack()) + "<br>";
  page += "<b>Громкость:</b> " + String(audioGetVolume()) + "<br>";
  page += "<b>Сирена:</b> " + String(audioIsSirenOn() ? "&#128386; ВКЛ" : "выкл") + "<br>";
  page += "<b>Мотор:</b> " + String(motorsGetSpeed()) +
          " | <b>Руль:</b> " + String(motorsGetServo()) + "<br>";
  page += "<b>IP:</b> " + WiFi.softAPIP().toString() + "<br>";

  // Отдельная строка: уровень Wi-Fi и состояние связи с пультом
  page += rssiLine() + "<br>";

  page += "<hr style='margin:16px 0'><b>Журнал:</b><br>";
  for (int i = 0; i < LOG_LINES; i++) {
    int idx = (logPos + i) % LOG_LINES; // от старых к новым
    if (logBuf[idx].length()) page += logBuf[idx] + "<br>";
  }

  page += "<hr style='margin:16px 0'>";
  page += "<a href='/update' style='font-size:18px'>Обновление прошивки</a>";
  page += "</div></body></html>";
  return page;
}

void netSetup() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  webLogAdd("AP запущена, IP: " + WiFi.softAPIP().toString());

  server.on("/", []() {
    server.send(200, "text/html", buildStatusPage());
  });
  server.begin();
  ElegantOTA.begin(&server);
  ElegantOTA.setAutoReboot(true);
}

void netLoop() {
  server.handleClient();
  ElegantOTA.loop();
  netCheckRssi();
}
