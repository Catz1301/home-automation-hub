#include <Arduino.h>
#include "WiFiManager.h"
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7796S_kbv.h>
#include "Screen.h"
#include "utils.h"
#include "StatusBar.h"
#include "CommunicationsScreen.h"

CommunicationsScreen::CommunicationsScreen(ScreenID id, Adafruit_ST7796S_kbv *tft, CommunicationsHelper *communicationsHelper) : Screen(id, tft, true, 10000), commsHelper(communicationsHelper)
{
    _id = id;
    _updateIntervalMs = 10 * 1000;
    _waitForInterval = true;
    _lastUpdatedMs = 0;
    Serial.println("[CommunicationsScreen] creating instance");
}

CommunicationsScreen::~CommunicationsScreen()
{
    Serial.println("[CommunicationsScreen] destroying instance");
}

void CommunicationsScreen::draw()
{
    Serial.println("[CommunicationsScreen] [draw] start of draw");
    tft->fillRect(0, __STATUSBAR_HEIGHT, 480, 320, tft->color565(60, 60, 60));
    uint8_t commsResult = commsHelper->getConnectionStatus();
    bool wifiConnected = (commsResult & 0b00001000) >> 3;
    bool whiskers_one  = (commsResult & 0b00000100) >> 2;
    bool catz_wtf      = (commsResult & 0b00000010) >> 1;
    bool hawsConnected = (commsResult & 0b00000001);
    
    // Status circles
    tft->setTextSize(2);
    tft->fillCircle(10, 32,  8, (wifiConnected) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 64,  8, (whiskers_one)  ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 96,  8, (catz_wtf)      ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 128, 8, (hawsConnected) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->setTextColor(ST7796S_WHITE);
    tft->setCursor(28, 24);
    tft->print(wifiConnected ? "WiFi connected" : "WiFi disconnected");
    tft->setCursor(28, 56);
    tft->print("http://whiskers.one/"); // wifi status
    tft->setCursor(28, 88);
    tft->print("http://catz.wtf/"); // whiskers.one status
    tft->setCursor(28, 120);
    tft->println((hawsConnected) ? "HA WS connected" : "HA WS disconnected");
    // needsRedraw = false;
}

void CommunicationsScreen::update(uint64_t currentUnixMs, bool screenSwitch)
{

    // Serial.println("[CommunicationScreen] [update] start of update");
    /* Serial.print("[CommunicationScreen] currentUnixMs = ");
    Serial.println((currentUnixMs));
    Serial.println((currentUnixMs));
    Serial.print("[CommunicationScreen] currentUnixMs - _lastUpdatedMs = ");
    Serial.println((currentUnixMs - _lastUpdatedMs)); */
    if (_lastUpdatedMs == 0) { // not drawn yet
        // get global status bar height
        //needsRedraw = true; // because we haven't drawn yet
        // fill rect at 0, 0+globalStatusBarHeight, 480, 320
        _lastUpdatedMs = millis();
    }
    if (millis() - _lastUpdatedMs >= 10000)
    { // 10 seconds so as to not flood my poor rrrrrrrrrrrrrrrrrrrrrrdddddpi
        
        this->needsUpdate = true;
        Serial.println("[CommunicationsScreen] [update] 10 seconds or longer... refreshing");
        commsHelper->getConnectionStatus();
        _lastUpdatedMs = millis();
    }

    // leave http requests in updateScreen() so that we can call it from draw() and update() as needed, and not have to wait for the next update() call to get the latest status
    uint8_t commsResult = commsHelper->getCachedConnectionStatus();
    bool wifiConnected = ((commsResult & 0b00001000) >> 3) != 0;
    // bool whiskers_one = ((commsResult & 0b00000100) >> 2) != 0;
    // bool catz_wtf = ((commsResult & 0b00000010) >> 1) != 0;
    bool hawsConnected = ((commsResult & 0b00000001)) != 0;
    if (
        wifiConnected != WiFi.isConnected() ||
        hawsConnected != commsHelper->isHAWSConnected()
    )
    {
        this->needsUpdate = true;
    }
}

void CommunicationsScreen::updateScreen(uint8_t reasonFlag = 0)
{
    uint8_t commsResult = commsHelper->getCachedConnectionStatus();
    bool wifiConnected = WiFi.isConnected();
    bool whiskers_one = ((commsResult & 0b00000100) >> 2) != 0;
    bool catz_wtf = ((commsResult & 0b00000010) >> 1) != 0;
    bool hawsConnected = commsHelper->isHAWSConnected();
    Serial.print("[HAWSManager] wifiConnected ");
    Serial.println(wifiConnected);
    Serial.print("[HAWSManager] whiskers_one ");
    Serial.println(whiskers_one);
    Serial.print("[HAWSManager] catz_wtf ");
    Serial.println(catz_wtf);
    Serial.print("[HAWSManager] hawsConnected ");
    Serial.println(hawsConnected);
    tft->setTextSize(2);
    // bool wifiConnected = WiFi.isConnected(), whiskers_one = testHTTPConnection("http://whiskers.one/"), catz_wtf = testHTTPConnection("http://catz.wtf/");
    tft->fillCircle(10, 32,  8, (wifiConnected) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 64,  8, (whiskers_one) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 96,  8, (catz_wtf) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->fillCircle(10, 128, 8, (hawsConnected) ? ST7796S_GREEN : convertHEXto565(0xff0000));
    tft->setTextColor(ST7796S_WHITE);
    tft->setCursor(28, 24);
    tft->println("                  ");
    tft->setCursor(28, 24);
    tft->print(WiFi.isConnected() ? "WiFi connected" : "WiFi disconnected");
    tft->setCursor(28, 56);
    tft->print("http://whiskers.one/"); // wifi status
    tft->setCursor(28, 88);
    tft->print("http://catz.wtf/"); // whiskers.one status
    tft->setCursor(28, 120);
    tft->println("                  ");
    tft->setCursor(28, 120);
    tft->println((hawsConnected) ? "HA WS connected" : "HA WS disconnected");
    // needsUpdate = false; // at end of updateScreen method. we're done and dope.
}