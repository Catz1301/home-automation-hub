#include <Arduino.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7796S_kbv.h>

#include "Screen.h"
#include "CommunicationsHelper.h"

class CommunicationsScreen : public Screen {
    public:
    CommunicationsScreen(ScreenID id, Adafruit_ST7796S_kbv *tftScreen, CommunicationsHelper *communicationsHelper);
    ~CommunicationsScreen();
    void draw(); // if screen needs redraw, go here;
    void update(uint64_t currentUnixMs, bool screenSwitch = false); // from main loop. if redraw isn't needed, draw returns immediately
    void updateScreen(uint8_t reasonFlag); //to update certain parts (buttons, circles, etc)
    bool lastWifiConnected = false;
    bool lastWhiskersOneConnected = false;
    bool lastCatzWtfConnected = false;
    bool lastHAWSConnected = false;
    

    private:
    CommunicationsHelper *commsHelper;
};