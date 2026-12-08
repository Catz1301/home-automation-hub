#include "Light.h"


Light::Light(const char *id, const char *friendlyName)
    : entity_id(id), friendly_name(friendlyName) {
        rgb[0] = 0;
        rgb[1] = 0;
        rgb[2] = 0;
        rgbw[0] = 0;
        rgbw[1] = 0;
        rgbw[2] = 0;
        rgbw[3] = 0;
    }

void Light::setRGB(uint8_t r, uint8_t g, uint8_t b) {
    rgb[0] = r;
    rgb[1] = g;
    rgb[2] = b;
}

void Light::setSupportedColorModes(JsonArray supportedColorModes) {
    supported_color_modes.clear();
    for (size_t i = 0; i < supportedColorModes.size(); i++) {
        const char *mode = supportedColorModes[i].as<const char *>();
        if (mode == nullptr) {
            continue;
        }

        if (strcmp(mode, "color_temp") == 0) {
            supported_color_modes.push_back(ColorType::COLOR_TEMP);
        }
        else if (strcmp(mode, "onoff") == 0) {
            supported_color_modes.push_back(ColorType::ON_OFF);
        }
        else if (strcmp(mode, "rgb") == 0) {
            supported_color_modes.push_back(ColorType::RGB);
        }
        else if (strcmp(mode, "rgbw") == 0) {
            supported_color_modes.push_back(ColorType::RGBW);
        }
    } 
}

void Light::setColorMode(const char *colorMode) {
    if (colorMode == nullptr) {
        color_mode = ColorType::ON_OFF;
        return;
    }

    if (strcmp(colorMode, "rgb") == 0) {
        color_mode = ColorType::RGB;
    }
    else if (strcmp(colorMode, "rgbw") == 0)
    {
        color_mode = ColorType::RGBW;
    }
    else if(strcmp(colorMode, "onoff") == 0)
    {
        color_mode = ColorType::ON_OFF;
    }
    else if(strcmp(colorMode, "color_temp") == 0)
    {
        color_mode = ColorType::COLOR_TEMP;
    }
    else {
        color_mode = ColorType::ON_OFF;
    }
}