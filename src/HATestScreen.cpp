#include "HATestScreen.h"

HATestScreen::HATestScreen(ScreenID id, Adafruit_ST7796S_kbv *tftScreen, HAWSManager *hawsManager)
    : Screen(id, tftScreen), _haws(hawsManager)
{
    _id = id;
    _updateIntervalMs = 1000;
    _waitForInterval = true;
    _lastUpdatedMs = 0;
    Serial.println("[HATestScreen] creating instance");
}

void HATestScreen::draw()
{
    tft->fillRect(0, __STATUSBAR_HEIGHT, 480, 320, ST7796S_LIGHTGREY);
    tft->setTextColor(ST7796S_WHITE);
    tft->setTextSize(1);
    tft->setCursor(2, __STATUSBAR_HEIGHT + 4);
    if (_haws->isConnected())
    {
            tft->println("Connected to Home Assistant Websocket");
            tft->printf("HA Version: %s\n", _haws->ha_version);
    }
    if (_haws->isAuthenticated())
    {
        tft->println("authenticated with web socket");
    }
    tft->println("TODO: Subscribe to events,\nthen do triggers.\nMake this a light screen");
}

void HATestScreen::update(uint64_t currentUnixMs)
{
    if (_lastUpdatedMs == 0) {
        needsRedraw = true;
        _lastUpdatedMs = millis();
    }

    if (millis() - _lastUpdatedMs >= _updateIntervalMs) {
        needsUpdate = true;
    }
}

void HATestScreen::updateScreen(uint8_t reason) {
    tft->setTextColor(ST7796S_WHITE);
    tft->setTextSize(1);
    tft->setCursor(2, __STATUSBAR_HEIGHT + 4);
    if (_haws->isConnected())
    {
        tft->println("Connected to Home Assistant Websocket");
        tft->printf("HA Version: %s\n", _haws->ha_version);
    }
    if (_haws->isAuthenticated())
    {
        tft->println("authenticated with web socket");
    }
    tft->println("TODO: Subscribe to events,\nthen do triggers.\nMake this a light screen");
}