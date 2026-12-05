#ifndef __HA_TEST_SCREEN_H
#define __HA_TEST_SCREEN_H

#include "StatusBar.h"
#include "Screen.h"
#include "ScreenManager.h"
#include "HAWSManager.h"

class HA_LightToggleScreen : public Screen {
    public:
    HA_LightToggleScreen(ScreenID id, Adafruit_ST7796S_kbv *tftScreen, HAWSManager *hawsManager);
    void update(uint64_t currentUnixMs, bool screenSwitch = false);
    void updateScreen(uint8_t reasonFlag = 0);
    void draw();
    private:
    HAWSManager *_haws;
};

#endif