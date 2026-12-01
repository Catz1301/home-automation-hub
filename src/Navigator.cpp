#include <Arduino.h>
#include "TouchManager.h"
#include "ScreenManager.h"
#include "Navigator.h"

Navigator::Navigator()
{
    lastShownMs = 0;
}

void Navigator::init(Adafruit_GFX *gfx)
{
    _previousScreenBtn.initButtonUL(gfx, 10, 285, 40, 40, ST7796S_GREENYELLOW, ST7796S_DARKGREY, ST7796S_WHITE, static_cast<char *>("<"), 2, 2);
    _nextScreenBtn.initButtonUL(gfx, 445, 285, 40, 40, ST7796S_GREENYELLOW, ST7796S_DARKGREY, ST7796S_WHITE, static_cast<char*>(">"), 2, 2);
}

void Navigator::drawNavButtons(Adafruit_ST7796S_kbv *tft)
{
    if (!_navInactive)
    {
        // lastShownMs = millis();
        if (millis() - lastShownMs >= 5000)
        {
            _navInactive = true;
        }
        else
        {
            _previousScreenBtn.drawButton();
            _nextScreenBtn.drawButton();
        }
    }
}

void Navigator::update(TouchManager *tm, Adafruit_ST7796S_kbv *tft, ScreenManager *screenManager)
{
    if (tm != nullptr)
    {
        if (tm->touched())
        {
            TS_Point tp = tm->getTouchedPoint();
            if (tp.y > 285)
            {
                _navInactive = false;
                lastShownMs = millis();
            }

            if (_previousScreenBtn.contains(tp.x, tp.y))
            { // previousButton
                _previousScreenBtn.press(true);
                // tft->fillCircle(55, 200, 6, ST7796S_MAGENTA);
                if (screenManager->getScreenCount() - 1 >= 1) {
                    screenManager->changeScreen(static_cast<ScreenID>(screenManager->getActiveScreen()->getId() - 1));
                }
            }
            if (_nextScreenBtn.contains(tp.x, tp.y))
            { // previousButton
                if (screenManager->getScreenCount() + 1 <=3) {
                    screenManager->changeScreen(static_cast<ScreenID>(screenManager->getActiveScreen()->getId() + 1));
                }
                _nextScreenBtn.press(true);
                // tft->fillCircle(322, 200, 6, ST7796S_OLIVE);
            }
        }
        else
        {
            _previousScreenBtn.press(false);
            _nextScreenBtn.press(false);
        }
    }
}