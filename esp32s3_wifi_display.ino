// ESP32-S3 + 1.8" TFT ST7735 (128x160) = WiFi display for Arduino Uno Q (Linux)
// Modes: stats dashboard / terminal text / image frames - sab kuch, ek screen pe.
// Libraries: Adafruit GFX, Adafruit ST7735 and ST7789 Library. Board: ESP32S3 Dev Module.
// Wiring: VCC->3V3 GND->GND SCK->GPIO12 SDA->GPIO11 RES->GPIO14 AO(DC)->GPIO9 CS->GPIO10 BL->3V3
// ESP32 joins HOME WiFi; screen shows its IP. Uno Q sends to that IP:
//   POST /stats?cpu=..&ram=..&temp=..&ip=..   -> dashboard
//   POST /text  (body = plain text lines)      -> terminal text
//   TCP port 8080, raw RGB565 128x160 = 40960 bytes -> image frame

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 14
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
WebServer server(80);
WiFiServer frameServer(8080);
uint8_t frameBuf[128 * 160 * 2];

void showIP() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_CYAN); tft.setTextSize(1);
  tft.setCursor(4, 4); tft.print("Uno Q WiFi Display");
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(4, 20); tft.print(WiFi.localIP());
  tft.setCursor(4, 36); tft.print("waiting for Uno Q...");
}

void setup() {
  SPI.begin(12, -1, 11, TFT_CS);
  tft.initR(INITR_BLACKTAB);  // rang galat lage toh INITR_GREENTAB / INITR_REDTAB
  tft.setRotation(1);
  tft.setSPISpeed(40000000);         // landscape 160x128
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE); tft.setCursor(4, 4); tft.print("WiFi...");

  const char* HOME_SSID = "Airtel_sury_0381";      // khud likhna
  const char* HOME_PASS = "Air@15495";  // password mujhe mat bhejna
  WiFi.mode(WIFI_STA);
  WiFi.begin(HOME_SSID, HOME_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(250);
  if (WiFi.status() != WL_CONNECTED) WiFi.softAP("Madhura-Screen", "vinebound");
  showIP();

  server.on("/stats", []() {
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextSize(1); tft.setTextColor(ST77XX_CYAN);
    tft.setCursor(4, 4); tft.print("UNO Q");
    tft.setTextColor(ST77XX_WHITE); tft.setTextSize(2);
    tft.setCursor(4, 24);  tft.print("CPU "); tft.print(server.arg("cpu")); tft.print("%");
    tft.setCursor(4, 52);  tft.print("RAM "); tft.print(server.arg("ram")); tft.print("%");
    tft.setCursor(4, 80);  tft.print("TMP "); tft.print(server.arg("temp")); tft.print("C");
    tft.setTextSize(1);
    tft.setCursor(4, 140); tft.print(server.arg("ip"));
    server.send(200, "text/plain", "ok");
  });

  server.on("/text", HTTP_POST, []() {
    String body = server.arg("plain");
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextSize(1); tft.setTextColor(ST77XX_GREEN);
    tft.setCursor(2, 2); tft.print(body.substring(0, 400));
    server.send(200, "text/plain", "ok");
  });

  server.begin();
  frameServer.begin();
}

void loop() {
  server.handleClient();
  static WiFiClient c;
  if (!c.connected()) c = frameServer.available();
  if (c.connected()) {
    // header: y_start(1) height(1) length(2, little endian), then RGB565 rows
    while (c.available() >= 4) {
      uint8_t hdr[4];
      c.read(hdr, 4);
      int y = hdr[0], h = hdr[1];
      int len = hdr[2] | (hdr[3] << 8);
      if (h == 0 || y + h > 128 || len > (int)sizeof(frameBuf)) { c.stop(); break; }
      int got = 0;
      unsigned long t0 = millis();
      while (got < len && millis() - t0 < 3000)
        if (c.available()) got += c.read(frameBuf + got, len - got);
      if (got == len) tft.drawRGBBitmap(0, y, (uint16_t*)frameBuf, 160, h);
      else { c.stop(); break; }
    }
  }
}
