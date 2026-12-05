#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include "Secrets.h"
#include "WiFiManager.h"
#include "HAWSManager.h"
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
                                                             timeoutDisconnectCount(4)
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

void HAWSManager::webSocketEvent(WStype_t type, uint8_t *payload, size_t length)
{
    Serial.print("[HAWSManager] WebSocket event: ");
    Serial.println(type);
    switch (type)
    {
    case WStype_CONNECTED:
        _connected = true;
        _failCount = 0;
        break;
    case WStype_DISCONNECTED:
        _connected = false;
        _authenticated = false;
        _heartbeatResponse = false;
        _heartbeatWaiting = false;
        heartbeatSentMs = 0;
        _failCount = 0;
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
        if (responseDoc["type"] == "auth_required") {
            _authenticate();
        }
        else if (responseDoc["type"] == "auth_ok")
        {
            _authenticated = true;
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
            if (responseDoc["success"] == true)
            {
                // handle result key
                if (responseDoc["id"] == _getDevicesListRequestId) {
                    // handle get devices list result
                    for (int i = 0; i < responseDoc["result"]["entities"].size(); i++) {
                        JsonObject entity = responseDoc["result"]["entities"][i];
                        _entityObjects.push_back(entity);
                        char devicesListStr[1024];
                        serializeJson(entity, devicesListStr);
                        Serial.println(devicesListStr);
                    }
                    Serial.print("[HAWSManager] [_handleResponse] [result] devicesList:");
                }
            }
            else
            {
                JsonObject errorObj = responseDoc["error"];
                _setError(errorObj["error"]);
            }
        }

        // Event Messages
        if (responseDoc["type"] == "event") {
            JsonObject eventDoc = responseDoc["event"];
            Serial.print("[HAWSManager] [_handleResponse] [event] eventDoc:");
            char eventDocStr[1024];
            serializeJsonPretty(eventDoc, eventDocStr);
            Serial.println(eventDocStr);
            JsonObject eventData = eventDoc["data"];
            stateChanged = true; // probably...

            // process lights. It's on to setting up my home in Home Assistant. I'm also a cat that consumes food.
        }



        return true;
    }
    // return false;
}
//TODO: slider for next light brightness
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
        if (!_subbedToStateChange)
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
        } else {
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
    if (_failCount > timeoutDisconnectCount) {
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

bool HAWSManager::getDevicesInit() {
    JsonDocument getDevicesDoc;
    _getDevicesListRequestId = _getNextAvailableID();
    getDevicesDoc["id"] = _getDevicesListRequestId;
    getDevicesDoc["type"] = "config/entitiy_registry/get";
    char docStr[512];
    serializeJson(getDevicesDoc, docStr);
    if (!_haws.sendTXT(docStr))
    {
        _setError("Failed to send HA WebSocket get_devices");
        return false;
    }
    return true;
}

void HAWSManager::processEntities() {
    for (auto entity : _entityObjects) {
        Entity newEntity;
        newEntity.entity_id = strdup(entity["ei"]);
        newEntity.state = false; // Initialize state to false, will be updated later
        newEntity.friendly_name = (entity["hn"]) ? strdup(entity["en"]) : strdup(entity["np"]);
        newEntity.device_class = strdup(entity["np"]);
        _entities.push_back(newEntity);
    }
}

std::vector<HAWSManager::Entity> HAWSManager::getEntities() {
    return _entities;
}