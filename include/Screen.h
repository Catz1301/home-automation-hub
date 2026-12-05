#ifndef __STATUSBAR_HEIGHT
#include "StatusBar.h"
#endif

#ifndef __SCREEN_H
#define __SCREEN_H

typedef int ScreenID;
#include <Arduino.h>
#include <Adafruit_ST7796S_kbv.h>

class Screen
{
public:
    Screen(int id, Adafruit_ST7796S_kbv *tftScreen, bool waitForInterval = true, int updateIntervalMs = 1000)
    : _id(id),
    tft(tftScreen),
    _waitForInterval(waitForInterval),
    _updateIntervalMs(updateIntervalMs) {}

    ~Screen()
    {
        // free(tft);
    }
    virtual void draw() = 0;
    virtual void update(uint64_t currentUnixMs, bool screenSwitch = false) = 0; // for main loop
    virtual void updateScreen(uint8_t reasonFlag = 0) = 0;                 // if this screen needs an update
    const ScreenID getId()
    {
        return _id;
    }
    void clearScreen() {
        tft->fillRect(0, __STATUSBAR_HEIGHT, 480, 320 - __STATUSBAR_HEIGHT, ST7796S_BLACK);
    }
    bool needsUpdate = false; // if this screen needs an update, it will be done in updateScreen()
    bool needsRedraw = false; // if this screen needs a complete redraw, do it in draw()
    bool hideStatusBar = false;
protected:
    bool _waitForInterval;
    int _updateIntervalMs;
    uint64_t _lastUpdatedMs;
    ScreenID _id;
    Adafruit_ST7796S_kbv *tft;
};

#endif