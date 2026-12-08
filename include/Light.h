#ifndef __LIGHT_H
#define __LIGHT_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>
// typedef unsigned char uint8_t;

class Light {
    enum State {
        OFF = 0,
        ON = 1
    };
    public:
    enum ColorType
    {
        ON_OFF = 0,
        RGB = 1,
        RGBW = 2,
        COLOR_TEMP = 3
    };
        String entity_id;
        bool state = false;
        String friendly_name;
        String device_class;
        ColorType color_mode = ON_OFF;
        int brightness = 0;
        uint8_t rgb[3] = {};
        uint8_t rgbw[4] = {};
        std::vector<ColorType> supported_color_modes;

        Light(const char *id, const char *friendlyName = "");
        void setRGB(uint8_t r, uint8_t g, uint8_t b);
        void setSupportedColorModes(JsonArray supportedColorModes);
        void setColorMode(const char *colorMode);
};

#endif