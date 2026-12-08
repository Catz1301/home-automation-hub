#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include "Secrets.h"
#include "WiFiManager.h"
#include "HAWSManager.h"
#include "Light.h"
// #include "utils.h"

HAWSManager::HAWSManager(uint16_t heartbeatIntervalMillis) : _initialized(false),
                                                             _connected(false),
                                                             _authenticated(false),
                                                             _subbedToStateChange(false),
                                                             _heartbeatResponse(false),
                                                             pingSent(false),
                                                             heartbeatSentMs(0),
                                                             _heartbeatWaiting(false),
                                                             _failCount(0),
                                                             heartbeatTimeoutMs(5000),
                                                             timeoutDisconnectCount(4),
                                                             _id(0),
                                                             _getInitialDeviceListId(0),
                                                             _subscriptionId(0),
                                                             _heartbeatId(0),
                                                             _devicesInitialized(false),
                                                             _hasError(false)
{
    heartbeatIntervalMs = heartbeatIntervalMillis;
    _initialized = true;
}

void HAWSManager::init()
{
    Serial.println("[HAWSManager] Initializing HA WebSocket connection");
    _haws.onEvent([this](WStype_t type, uint8_t *payload, size_t length)
                  { webSocketEvent(type, payload, length); });
    _haws.begin("192.168.0.151", 8123, "/api/websocket", "");
    // _authenticate();
    // _haws.enableHeartbeat(30000, 2000, 4);
}

void HAWSManager::closeConnection()
{
    Serial.println("[HAWSManager] Closing HA WebSocket connection");
    _haws.disconnect();
    _connected = false;
    _authenticated = false;
    _heartbeatResponse = false;
    _heartbeatWaiting = false;
    heartbeatSentMs = 0;
    _failCount = 0;
    this->_entities.clear();
    this->_getInitialDeviceListId = 0;
    this->_subscriptionId = 0;
    this->_heartbeatId = 0;
    _subbedToStateChange = false;
    _devicesInitialized = false;
    _id = 0;
}

void HAWSManager::webSocketEvent(WStype_t type, uint8_t *payload, size_t length)
{
    Serial.print("[HAWSManager] WebSocket event: ");
    Serial.println(type);
    switch (type)
    {
    case WStype_CONNECTED:
        _connected = true;
        _failCount = 0;
        Serial.println("[HAWSManager] WebSocket connected");
        break;
    case WStype_DISCONNECTED:
        if (length >= 2)
        {
            uint16_t closeCode = (payload[0] << 8) | payload[1];
            Serial.printf("[HAWSManager] [webSockerEvent] [DISCONNECTED] %u\n", closeCode);
        }
        Serial.println("[HAWSManager] WebSocket disconnected");
        _subbedToStateChange = false;
        _subscriptionId = 0;
        _getInitialDeviceListId = 0;
        _heartbeatId = 0;
        _entities.clear();
        _hasError = true;
        snprintf(err_str, sizeof(err_str), "%s", "WebSocket disconnected");
        _haws.disconnect();
        _connected = false;
        _authenticated = false;
        _heartbeatResponse = false;
        _heartbeatWaiting = false;
        heartbeatSentMs = 0;
        _failCount = 0;
        _id = =;
        _devicesInitialized = false;
        break;
    case WStype_TEXT:
        Serial.write(payload, length);
        Serial.println();
        _handleResponse(payload, length);
        break;
    }
}

bool HAWSManager::_handleResponse(uint8_t *payload, size_t length)
{
    JsonDocument responseDoc;
    DeserializationError err = deserializeJson(responseDoc, payload);
    if (err)
    {
        Serial.print("[HAWSManager] Error parsing JSON response. deserializeJson returned ");
        Serial.println(err.c_str());
        _setError(err.c_str());
        return false;
    }
    else
    {
        // Authentication messages
        if (responseDoc["type"] == "auth_required")
        {
            _authenticate();
        }
        else if (responseDoc["type"] == "auth_ok")
        {
            _authenticated = true;
            if (!getDevicesInit())
            {
                Serial.println(err_str);
                _devicesInitialized = false;
            }
            // else
            // {
            //     _devicesInitialized = true;
            // }
            const char *haVersion = responseDoc["ha_version"] | "unknown";
            snprintf(ha_version, sizeof(ha_version), "%s", haVersion);
        }
        else if (responseDoc["type"] == "auth_invalid")
        {
            _setError(responseDoc["message"]);
            return false;
        }

        // Ping Pong Messages
        if (responseDoc["type"] == "pong")
        {
            _heartbeatResponse = true;
        }

        // Result Messages
        if (responseDoc["type"] == "result")
        {
            // char prettyResult[2048];
            // Serial.println("[HAWSManager] [_handleResponse] [response.type == 'result']");
            // Serial.println(serializeJsonPretty(responseDoc, prettyResult));
            if (responseDoc["success"] == true)
            {
                // handle result key
                if (responseDoc["id"] == _getInitialDeviceListId)
                {
                    _getInitialDeviceListAwk = true;
                    // processEntities(responseDoc["result"]);
                }
            }
            else
            {
                const char *errMsg = responseDoc["error"]["message"] | "Unknown HA Error";
                _setError(errMsg);
            }
        }

        // Event Messages
        if (responseDoc["type"] == "event")
        {
            if (_getInitialDeviceListAwk == true)
            {
                // serial print
                if (responseDoc.containsKey("event") && responseDoc["event"].containsKey("result") && !responseDoc["event"]["result"].isNull())
                {
                    // serial print
                    Serial.println("[HAWSManager] [_handleResponse] [type == event] processing entities...");
                    processEntities(responseDoc["event"]["result"]);
                    JsonDocument unSubDoc;
                    unSubDoc["id"] = _getNextAvailableID();
                    unSubDoc["type"] = "unsubscribe_events";
                    unSubDoc["subscription"] = _getInitialDeviceListId;
                    char docStr[512];
                    serializeJson(unSubDoc, docStr);
                    if (!_haws.sendTXT(docStr)) {
                        _setError("failed to unsubscribe to render_template");
                    }
                    if (!_setupSubscriptions()) {
                        Serial.println(err_str);
                    }

                }
            }
            // Serial.print("[HAWSManager] [_handleResponse] [event] eventDoc:");
            // char eventDocStr[1024];
            // serializeJsonPretty(eventDoc, eventDocStr);
            // Serial.println(eventDocStr);
            // JsonObject eventData = eventDoc["data"];
            // stateChanged = true; // probably...

            // process lights. It's on to setting up my home in Home Assistant. I'm also a cat that consumes food.
        }

        return true;
    }
    // return false;
}
// TODO: slider for next light brightness
void HAWSManager::heartbeat()
{
    if (WiFi.isConnected())
    {
        if (_connected && _authenticated)
        {
            JsonDocument pingDoc;
            pingDoc["id"] = _getNextAvailableID();
            pingDoc["type"] = "ping";
            char pingStr[256];
            serializeJson(pingDoc, pingStr);
            if (_haws.sendTXT(pingStr))
            {
                _heartbeatResponse = false;
                _heartbeatWaiting = true;
                heartbeatSentMs = millis();
            }
            else
            {
                _setError("Failed to send HA WebSocket heartbeat");
            }
        }
    }
    else
    {
        _connected = false;
        _haws.disconnect();
        _authenticated = false;
        _setError("WiFi Disconnected");
    }
}

void HAWSManager::update()
{
    _haws.loop();

    if (_connected && _authenticated)
    {
        // Heartbeat
        if (_heartbeatWaiting == false)
        {
            // first time check
            if (heartbeatSentMs == 0)
            {
                heartbeat();
            }

            // normal running, run heartbeat
            if (heartbeatSentMs != 0 && millis() - heartbeatSentMs >= heartbeatIntervalMs)
            {
                heartbeat();
            }
        }
        else
        {
            if (_heartbeatResponse == true)
            {
                _heartbeatResponse = false;
                _heartbeatWaiting = false;
                _failCount = 0;
            }
            else if (millis() - heartbeatSentMs >= heartbeatTimeoutMs)
            {
                _heartbeatWaiting = false;
                _failCount++;
            }
        }
    }
    if (_failCount > timeoutDisconnectCount)
    {
        _haws.disconnect();
    }
}

void HAWSManager::_setError(const char *errorStr)
{
    _hasError = true;
    snprintf(err_str, sizeof(err_str), "%s", errorStr);
}

bool HAWSManager::hasError(char *errorStr)
{
    errorStr = (_hasError) ? err_str : nullptr;
    return _hasError;
}

void HAWSManager::clearError()
{
    _hasError = false;
    err_str[0] = '\0';
}

bool HAWSManager::isConnected()
{
    return _connected;
}

bool HAWSManager::isAuthenticated()
{
    return _authenticated;
}

void HAWSManager::_authenticate()
{
    JsonDocument authDoc;
    authDoc["type"] = "auth";
    authDoc["access_token"] = __HALTTOKEN;
    char authStr[512];
    serializeJson(authDoc, authStr);
    if (!_haws.sendTXT(authStr))
    {
        _setError("Failed to send HA WebSocket authentication");
    }
}

uint32_t HAWSManager::_getNextAvailableID()
{
    _id++;
    return _id;
}

bool HAWSManager::getDevicesInit()
{
    JsonDocument getDevicesDoc;
    _setError("Not Yet Implemented");
    getDevicesDoc["id"] = _getNextAvailableID();
    getDevicesDoc["type"] = "render_template";

    getDevicesDoc["template"] =
        "["
        "{% for s in states.light %}"
        "{"
        "\"entity_id\": {{ s.entity_id | to_json }},"
        "\"state\": {{ s.state | to_json }},"
        "\"attributes\": {"
        "\"friendly_name\": {{ s.attributes.get('friendly_name', s.entity_id) | to_json }},"
        "\"supported_color_modes\": {{ s.attributes.get('supported_color_modes', ['onoff']) | to_json }},"
        "\"color_mode\": {{ s.attributes.get('color_mode', 'onoff') | to_json }},"
        "\"brightness\": {{ s.attributes.get('brightness', 0) | to_json }},"
        "\"rgb_color\": {{ s.attributes.get('rgb_color', [0,0,0]) | to_json }},"
        "\"rgbw_color\": {{ s.attributes.get('rgbw_color', [0,0,0,0]) | to_json }}"
        "}"
        "}{{ ',' if not loop.last else '' }}"
        "{% endfor %}"
        "]";
    char docStr[1024];
    size_t len = serializeJson(getDevicesDoc, docStr);
    if (len == 0 || len >= sizeof(docStr))
    {
        _setError("Template JSON buffer overflow");
        return false;
    }

    Serial.printf("[HAWSManager] [getDevicesInit] docStr:\n %s", docStr);

    if (!_haws.sendTXT(docStr))
    {
        _setError("Failed to send HA WS render_template");
        return false;
    }
    return true;
}

void HAWSManager::processEntities(JsonArray result)
{
    for (auto entity : result)
    {
        char resultStr[1024];
        char *attributes = "attributes";
        if (entity.containsKey("entity_id"))
        {
            String entityID = entity["entity_id"];
            if (entityID.startsWith("light."))
            {
                Serial.print("[HAWSManager] [processEntities] entityID: ");
                Serial.println(entityID);
                Light newLight(strdup(entity["entity_id"]));
                // newEntity.entity_id = strdup(entity["entity_id"]);
                newLight.state = (strcmp(entity["state"], "on") == 0) ? true : false; // Initialize state to true if "on"
                if (entity[attributes].containsKey("friendly_name"))
                    newLight.friendly_name = strdup(entity[attributes]["friendly_name"]);
                newLight.setSupportedColorModes(entity[attributes]["supported_color_modes"]);
                newLight.setColorMode(entity[attributes]["color_mode"]);
                if (entity[attributes].containsKey("brightness"))
                    newLight.brightness = entity[attributes]["brightness"];

                if (newLight.color_mode == newLight.RGB)
                {
                    if (entity[attributes].containsKey("rgb_color"))
                    {
                        newLight.setRGB(entity[attributes]["rgb_color"][0], entity[attributes]["rgb_color"][1], entity[attributes]["rgb_color"][2]);
                    }
                }
                else if (newLight.color_mode == newLight.RGBW)
                {
                    if (entity[attributes].containsKey("rgbw_color"))
                    {
                        newLight.setRGB(entity[attributes]["rgbw_color"][0], entity[attributes]["rgbw_color"][1], entity[attributes]["rgbw_color"][2]);
                    }
                }

                _entities.push_back(newLight);
            }
            // Entity newEntity;
        }
    }
}

bool HAWSManager::_setupSubscriptions()
{
    JsonDocument setupSubsDoc;
    _entitySubscriptionId = _getNextAvailableID();
    setupSubsDoc["id"] = _entitySubscriptionId;
    setupSubsDoc["type"] = "subscribe_entities";
    // setupSubsDoc["entity_ids"].createNestedArray();
    for (auto light : getLights()) {
        setupSubsDoc["entity_ids"].add(light.entity_id);
    }
    char docStr[1024];
    serializeJson(setupSubsDoc, docStr);
    if (!_haws.sendTXT(docStr)) {
        _setError("Couldn't send subscription request");
        return false;
    }
    Serial.println("[HAWSManager] [_setupSubscriptions] subscription sent");
    return true;
}

std::vector<Light> HAWSManager::getLights()
{
    return _entities;
}