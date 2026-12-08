#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WiFiAP.h>
#include <WiFiClient.h>
#include <WiFiScan.h>
#include <WiFiMulti.h>
#include <WiFiServer.h>
#include <WiFiSTA.h>
#include <WiFiType.h>
#include <WiFiGeneric.h>

/***************************************************
  This is our library for the Adafruit HX8357D Breakout
  ----> http://www.adafruit.com/products/2050

  Check out the links above for our tutorials and wiring diagrams
  These displays use SPI to communicate, 4 or 5 pins are required to
  interface (RST is optional)
  Adafruit invests time and resources providing this open source code,
  please support Adafruit and open-source hardware by purchasing
  products from Adafruit!

  Written by Limor Fried/Ladyada for Adafruit Industries.
  MIT license, all text above must be included in any redistribution
  ****************************************************/

#include <SPI.h>
#include <Preferences.h>
#include "Adafruit_GFX.h"
#include "Adafruit_ST7796S_kbv.h"
#include "utils.h"
#include <HTTPClient.h>
#include "StatusBar.h"
#include "WiFiManager.h"
#include "TimeManager.h"
#include "Screen.h"
#include "ScreenManager.h"
#include "CommunicationsScreen.h"
#include "HA_LightToggleScreen.h"
#include <Bonezegei_DS1307.h>
// #include <SD.h>
#include "TouchManager.h"
#include "Navigator.h"
#include "HAWSManager.h"
#include "pins.h"

void setup();
void loop();
void updateStatusBar();
Bonezegei_DS1307 rtc(0x68);
// SDClass sd;
// WiFiUDP ntpUDP;
// NTPClient timeClient(ntpUDP);

const char *ssid = "ARRIS-959D";
const char *password = "4Ym6jHhd4y7y";
// const char *ntpServer = "pool.ntp.org";

// const long gmtOffset_sec = -18000;
// const char *tzInfo = "EST5EDT,M3.2.0,M11.1.0";

// volatile bool timeReady = false;
// Use hardware SPI (on Uno, #13, #12, #11) and the above for CS/DC
Adafruit_ST7796S_kbv tft = Adafruit_ST7796S_kbv(TFT_CS, TFT_DC, TFT_RST);
// SoftSPI - note that on some processors this might be *faster* than hardware SPI!
// Adafruit_ST7796S_kbv tft = Adafruit_ST7796S_kbv(TFT_CS, TFT_DC, MOSI, SCK, TFT_RST, MISO);
TouchManager touchManager = TouchManager(TC_CS, TC_IRQ);
SPIClass tcSPI = SPIClass();
// SPIClass sdSPI = SPIClass();
WiFiManager wifiManager = WiFiManager();
TimeManager timeManager = TimeManager(rtc);
ScreenManager screenManager = ScreenManager();
Preferences preferences;
Navigator nav = Navigator();
// Screens
HAWSManager haws = HAWSManager();
CommunicationsHelper commsHelper = CommunicationsHelper(&haws);
CommunicationsScreen commsScreen = CommunicationsScreen(static_cast<ScreenID>(1), &tft, &commsHelper);
HA_LightToggleScreen haScreen = HA_LightToggleScreen(static_cast<ScreenID>(2), &tft, &haws);
ulong lastLoopus = 0;
bool sdInitialized = false;
bool hasSD = false;
bool rtcFlag = false;

void setup()
{
  Serial.begin(921600);
  Serial.setDebugOutput(true);
  /* sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  SDFile bootSplash;
  if (sd.begin(SD_CS)) sdInitialized = true;
  if (sdInitialized && sd.exists("/boot_splash.bin")) {
    bootSplash = SD.open("/boot_splash.bin", FILE_READ);

    uint8_t splashBuffer[bootSplash.size()];
    //TODO: while not at end read byte at i and i + 1. put together to make uint16_t. read that buffer.
    bootSplash.readBytes(splashBuffer, sizeof(splashBuffer));

  } */
  /* for (uint8_t t = 4; t > 0; t--)
  {
    Serial.printf("[SETUP] BOOT WAIT %d...\n", t);
    Serial.flush();
    delay(1000);
  } */
  rtc.begin();
  rtc.setSQWE(true, Bonezegei_DS1307::SQW_Frequency::SQW_1HZ);
  tft.begin();
  tft.setRotation(3);
  // tcSPI.begin(TC_SCK, TC_MISO, TC_MOSI, TC_IRQ);
  touchManager.init(TC_CS, TC_MISO, TC_MOSI, TC_SCK);
  touchManager.tc.setRotation(3);
  wifiManager.init(ssid, password);
  // timeClient.begin();
  nav.init(&tft);
  screenManager.addScreen(&commsScreen);
  screenManager.addScreen(&haScreen);
  screenManager.changeScreen(static_cast<ScreenID>(1));
  Serial.println("Send 'c' over serial to start touch calibration.");

  haws.init();
  // haws.getDevicesInit();
  attachInterrupt(digitalPinToInterrupt(RTC_IRQ), updateStatusBar, FALLING);
  interrupts();
}

void loop(void)
{
  // ulong startus = micros();
  tft.setRotation(3);
  touchManager.tc.setRotation(3);
  if (Serial.available())
  {
    char command = Serial.read();
    if (command == 'c' || command == 'C')
    {
      touchManager.runTouchCalibration(screenManager.getActiveScreen(), &tft);
    }
    else if (command == 'g' || command == 'G')
    {
      haws.getDevicesInit();
    }
    else if (command == 'p' || command == 'P')
    {
      if (haws.isConnected() && haws.isAuthenticated())
      {
        Serial.println("[HAWSManager] Sending ping");
        haws.heartbeat();
      }
    }
    else if (command == 'a' || command == 'A')
    {
      if (haws.isConnected())
      {
        Serial.println("[HAWSManager] Sending authentication request");
        haws._authenticate();
      }
    } else if (command == 'k' || command == 'K') {
      haws.closeConnection();
    }
    else if (command == 'R' || command == 'R')
    {
      if (haws.isConnected() && haws.isAuthenticated())
      {
        Serial.println("[HAWSManager] Retrieving lights");
        std::vector<Light> lights = haws.getLights();
        for (auto light : lights)
        {
          Serial.print("[HAWSManager] Light entity_id: ");
          Serial.println(light.entity_id);
          Serial.print("[HAWSManager] Light friendly_name: ");
          Serial.println(light.friendly_name);
          Serial.print("[HAWSManager] Light state: ");
          Serial.println(light.state ? "on" : "off");
          Serial.print("[HAWSManager] Light color_mode: ");
          Serial.println(light.color_mode);
          if (light.color_mode == light.RGB)
          {
            Serial.print("[HAWSManager] Light RGB values: ");
            Serial.print(light.rgb[0]);
            Serial.print(", ");
            Serial.print(light.rgb[1]);
            Serial.print(", ");
            Serial.println(light.rgb[2]);
          }
          else if (light.color_mode == light.RGBW)
          {
            Serial.print("[HAWSManager] Light RGBW values: ");
            Serial.print(light.rgbw[0]);
            Serial.print(", ");
            Serial.print(light.rgbw[1]);
            Serial.print(", ");
            Serial.print(light.rgbw[2]);
            Serial.print(", ");
            Serial.println(light.rgbw[3]);
          }
        }
      }
    }
  }
  if (touchManager.tc.touched())
  {
    Serial.println("[TouchManager] touch detected");
    // TS_Point mappedTp = touchManager.getTouchedPoint();
    // tft.fillCircle(mappedTp.x, mappedTp.y, 4, ST7796S_CYAN);
  }
  uint64_t currentTimeMs = 0;
  if (!screenManager.requestHideStatusBar && rtcFlag)
  {
    StatusBar::clear(&tft);
    StatusBar::draw(&rtc, &tft, WiFi.isConnected());
    rtcFlag = false;
  }

  haws.update();
  char *errorString = nullptr;
  haws.hasError(errorString);
  if (errorString)
    Serial.println(errorString);
  nav.update(&touchManager, &tft, &screenManager);
  // if (nav.hidden == false);
  nav.drawNavButtons(&tft);
  timeManager.getUnixMs(currentTimeMs);
  screenManager.updateAndDraw(currentTimeMs);
  // delay ();
}

// TC ISR - No Params or non-void returns!
void updateStatusBar()
{
  rtcFlag = true;
}