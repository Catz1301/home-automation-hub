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
                                                             _id(1),
                                                             _getInitialDeviceList(0),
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
    this->_getInitialDeviceList = 0;
    this->_subscriptionId = 0;
    this->_heartbeatId = 0;
    _subbedToStateChange = false;
    _devicesInitialized = false;
    _id = 1;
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
        Serial.println("[HAWSManager] WebSocket disconnected");
        _subbedToStateChange = false;
        _subscriptionId = 0;
        _getInitialDeviceList = 0;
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
        _id = 1;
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
            snprintf(ha_version, sizeof(ha_version), "%s", strdup(responseDoc["ha_version"]));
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
            char prettyResult[2048];
            Serial.println("[HAWSManager] [_handleResponse] [response.type == 'result']");
            Serial.println(serializeJsonPretty(responseDoc, prettyResult));
            if (responseDoc["success"] == true)
            {
                // handle result key
                if (responseDoc["id"] == _getInitialDeviceList)
                {
                    _devicesInitialized = true;
                    processEntities(responseDoc["result"]);
                }
            }
            else
            {
                _setError(strdup(responseDoc["error"]["message"]));
            }
        }

        // Event Messages
        if (responseDoc["type"] == "event")
        {
            JsonObject eventDoc = responseDoc["event"];
            Serial.print("[HAWSManager] [_handleResponse] [event] eventDoc:");
            char eventDocStr[1024];
            serializeJsonPretty(eventDoc, eventDocStr);
            Serial.println(eventDocStr);
            JsonObject eventData = eventDoc["data"];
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
    if (WiFiManager::confirmConnection(3))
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
        if (_devicesInitialized == true && !_subbedToStateChange)
        {
            JsonDocument subStateChangeDoc;
            subStateChangeDoc["id"] = _getNextAvailableID();
            subStateChangeDoc["type"] = "subscribe_events";
            subStateChangeDoc["event_type"] = "state_changed";
            char docStr[256];
            serializeJson(subStateChangeDoc, docStr);
            Serial.print("[HAWSManager] [update] [subToStateChange] char docStr = ");
            Serial.println(docStr);
            _haws.sendTXT(docStr);
            _subbedToStateChange = true;
        }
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
    /* JsonDocument getDevicesDoc;
    _getInitialDeviceList = _getNextAvailableID();
    getDevicesDoc["id"] = _getInitialDeviceList;
    getDevicesDoc["type"] = "get_states";
    char docStr[256];
    serializeJson(getDevicesDoc, docStr);
    Serial.print("[HAWSManager] [getDevicesInit] char docStr = ");
    Serial.println(docStr); */
    Serial.println("[HAWSManager] [getDevicesInit] commandStr: {\"id\": 1, \"type\": \"get_states\"}");
    if (!_haws.sendTXT("{\"id\": 1, \"type\": \"get_states\"}"))
    {
        _setError("Failed to send HA WebSocket get_devices");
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
        serializeJson(entity, resultStr);
        Serial.println("[HAWSManager] [processEntitys] in iterator. entity: ");
        Serial.println(resultStr);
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
            else
            {
                Serial.println("[HAWSManager] [processEntities] Failed to duplicate entity ID string");
            }
            // Entity newEntity;
        }
    }
}

std::vector<Light> HAWSManager::getLights()
{
    return _entities;
}