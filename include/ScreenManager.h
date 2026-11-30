#ifndef __SCREEN_MANAGER_H
#define __SCREEN_MANAGER_H

#include "Screen.h"
#include <vector>
class ScreenManager {
public:
    ScreenManager();
    ~ScreenManager();
    void updateAndDraw(uint64_t currentUnixMs);
    void addScreen(Screen *newScreen);
    void changeScreen(ScreenID newScreenId);
    int getScreenCount();
    Screen* getActiveScreen();
    bool requestHideStatusBar = false;
    private:
    Screen *_activeScreen;
    std::vector<Screen *> _screens;
    
};

#endif