#include <WiFi.h>
#include <time.h>
#include "Mono.h"
#include "Forecast.h"

// 只在自己的电脑上填写 Wi-Fi 信息。示例坐标为上海市中心。
const char WIFI_NAME[] = "";
const char WIFI_PASS[] = "";
const char PLACE[] = "SHANGHAI";  // 最多 8 个英文字母
constexpr float LATITUDE = 31.2304f;
constexpr float LONGITUDE = 121.4737f;
constexpr uint32_t REFRESH_MS = 15UL * 60 * 1000;
constexpr uint32_t RETRY_MS = 60000;

Mono oled;
weather::Forecast forecast;
bool configured = false, hasData = false, attempted = false;
const char *problem = "WIFI CONNECTING";
uint32_t lastTry = 0, lastSuccess = 0, lastConnect = 0, lastFrame = 0;

void message(const char *text) {
  oled.clear();
  oled.text(0, 1, PLACE);
  oled.box(0, 12, 128, 1);
  oled.text(0, 27, text);
  oled.text(0, 56, "OPEN-METEO");
  oled.flush();
}

void skyIcon(int code) {
  if (code <= 2) {
    oled.disc(105, 20, 7);
    oled.disc(105, 20, 4, false);
    oled.box(104, 10, 3, 2);
    oled.box(104, 29, 3, 2);
    oled.box(94, 19, 3, 2);
    oled.box(114, 19, 3, 2);
  }
  if (code >= 2) {
    oled.disc(105, 23, 7);
    oled.disc(97, 26, 5);
    oled.disc(114, 26, 5);
    oled.box(97, 25, 18, 6);
  }
  if (code >= 51)
    for (int x = 98; x <= 115; x += 8) oled.box(x, 33, 2, 4);
}

void drawWeather(uint32_t now) {
  if (!hasData) {
    message(problem);
    return;
  }
  char line[48];
  oled.clear();
  if ((now / 6000) % 2 == 0) {
    snprintf(line, sizeof(line), "%-8.8s %.11s", PLACE, forecast.localTime + 5);
    oled.text(0, 0, line);
    snprintf(line, sizeof(line), "%.1fC", forecast.temperature);
    oled.text(0, 17, line, 2);
    skyIcon(forecast.code);
    snprintf(line, sizeof(line), "RH %d%%  %s", forecast.humidity, weather::description(forecast.code));
    oled.text(0, 40, line);
  } else {
    oled.text(0, 0, "DATE    LO  HI  RAIN");
    oled.box(0, 9, 128, 1);
    for (int i = 0; i < 3; ++i) {
      const weather::Day &d = forecast.days[i];
      char chance[8] = "--";
      if (d.rain >= 0 && d.rain <= 100) snprintf(chance, sizeof(chance), "%d%%", d.rain);
      snprintf(line, sizeof(line), "%.5s %4d%4d  %4s", d.date + 5, d.low, d.high, chance);
      oled.text(0, 14 + i * 13, line);
    }
  }
  oled.box(0, 51, 128, 1);
  unsigned long minutes = (now - lastSuccess) / 60000;
  if (problem) snprintf(line, sizeof(line), "STALE %luM", minutes);
  else snprintf(line, sizeof(line), "OPEN-METEO  %luM AGO", minutes);
  oled.text(0, 56, line);
  oled.flush();
}

void setup() {
  Serial.begin(115200);
  if (!oled.begin(0x3C)) Serial.println("OLED unavailable. Serial output only.");
  if (!WIFI_NAME[0] || LATITUDE < -90 || LATITUDE > 90 || LONGITUDE < -180 || LONGITUDE > 180) {
    Serial.println("Set WIFI_NAME, WIFI_PASS, LATITUDE and LONGITUDE in the sketch.");
    message("CHECK WIFI / COORDS");
    return;
  }
  configured = true;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  lastConnect = millis();
  configTime(0, 0, "ntp.aliyun.com", "time.cloudflare.com", "pool.ntp.org");
  message(problem);
}

void loop() {
  if (!configured) {
    delay(500);
    return;
  }
  uint32_t now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    problem = "WIFI CONNECTING";
    if (now - lastConnect >= 30000) {
      lastConnect = now;
      Serial.println("Retrying 2.4 GHz Wi-Fi");
      WiFi.reconnect();
    }
  } else if (time(nullptr) < 1704067200) {
    problem = "WAIT FOR NTP";
  } else if (!attempted || now - lastTry >= (problem ? RETRY_MS : REFRESH_MS)) {
    if (!hasData) message("REQUESTING WEATHER");
    attempted = true;
    problem = weather::download(LATITUDE, LONGITUDE, forecast);
    lastTry = millis();
    if (problem) {
      Serial.println(problem);
    } else {
      hasData = true;
      lastSuccess = lastTry;
      Serial.printf("Open-Meteo %s %s: %.1f C, RH %d%%, %s\n", PLACE, forecast.localTime,
                    forecast.temperature, forecast.humidity, weather::description(forecast.code));
      for (const auto &d : forecast.days)
        Serial.printf("%s  %d..%d C, rain max %d%% (-1 unknown), %s\n",
                      d.date, d.low, d.high, d.rain, weather::description(d.code));
    }
  }
  now = millis();
  if (now - lastFrame >= 500) {
    lastFrame = now;
    drawWeather(now);
  }
  delay(30);
}
