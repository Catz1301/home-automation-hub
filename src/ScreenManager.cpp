#include "ScreenManager.h"
#include "Screen.h"

ScreenManager::ScreenManager()
{
}

ScreenManager::~ScreenManager()
{
    for (int i = 0; i < _screens.size(); ++i)
    {
        delete _screens.at(i);
    }
    delete _activeScreen;
    _screens.clear();
}

void ScreenManager::setUpdateReason(uint8_t reasonFlag)
{
    _updateReason = reasonFlag;
}

void ScreenManager::updateAndDraw(uint64_t currentUnixMs)
{
    if (_activeScreen != nullptr)
    {
        requestHideStatusBar = _activeScreen->hideStatusBar;
        _activeScreen->update(currentUnixMs);
        if (_activeScreen->needsRedraw)
        {
            _activeScreen->draw();
            _activeScreen->needsRedraw = false;
            return;
        }
        if (_activeScreen->needsUpdate)
        {
            _activeScreen->updateScreen(_updateReason);
            _activeScreen->needsUpdate = false;
            return;
        }
    }
}

void ScreenManager::addScreen(Screen *newScreen)
{
    _screens.push_back(newScreen);
}

void ScreenManager::changeScreen(ScreenID newScreenId)
{
    if (_activeScreen != nullptr) {
        _activeScreen->clearScreen();
    }
    // if (_screens.size() == 0) return;
    for (int i = 0; i < _screens.size(); i++)
    {
        if (newScreenId == _screens.at(i)->getId())
        {
            _activeScreen = _screens.at(i);
            _activeScreen->draw();
        }
    }
}

Screen *ScreenManager::getActiveScreen()
{
    return _activeScreen;
}

int ScreenManager::getScreenCount()
{
    return _screens.size();
}