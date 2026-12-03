#ifndef __STATUSBAR_H
#define __STATUSBAR_H
#include <Bonezegei_DS1307.h>
#include <Adafruit_ST7796S_kbv.h>
#include "utils.h"

#define __STATUSBAR_HEIGHT 18
class StatusBar {
    public:
        static void draw(Bonezegei_DS1307 *rtc, Adafruit_ST7796S_kbv *tft, bool wifiConnected = false);
        static void clear(Adafruit_ST7796S_kbv *tft);
        static void updateSeconds(Bonezegei_DS1307 *rtc, Adafruit_ST7796S_kbv *tft);
};

#endif