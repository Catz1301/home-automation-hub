// HomeAssistantWebsocket Manager
#ifndef __HAWSMANAGER_H
#define __HAWSMANAGER_H

#include <ArduinoJson.h>
#include <WebSocketsClient.h>
#include <vector>

class HAWSManager
{
public:
    struct Entity
    {
        char *entity_id;
        bool state;
        char *friendly_name;
        char *device_class;
    };

public:
    HAWSManager(uint16_t heartbeatIntervalMillis = 30000);
    void init();
    void heartbeat();
    void webSocketEvent(WStype_t type, uint8_t *payload, size_t length);
    void clearError();
    bool hasError(char *errorStr);
    bool isConnected();
    bool isAuthenticated();
    void update();
    void processEntities();
    std::vector<Entity> getEntities();
    bool getDevicesInit();
    bool pingSent;
    // uint32_t lastsheartbeatSentMs;
    uint32_t heartbeatSentMs;
    uint16_t heartbeatIntervalMs;
    uint16_t heartbeatTimeoutMs;
    uint8_t timeoutDisconnectCount;
    char err_str[128] = {};
    char ha_version[12] = {};
    bool stateChanged = true;

private:
    std::vector<Entity> _entities;
    bool _hasError;
    uint32_t _id;
    bool _heartbeatWaiting;
    bool _heartbeatResponse;
    uint8_t _eventsSubscription = 0;
    uint8_t _failCount;
    void _authenticate();
    bool _authenticated;
    bool _subbedToStateChange;
    uint32_t _getDevicesListRequestId = 0;
    uint32_t _getNextAvailableID();
    bool _handleResponse(uint8_t *payload, size_t length);
    void _setError(const char *errorStr);
    WebSocketsClient _haws;
    std::vector<JsonObject> _entityObjects;
    bool _initialized, _connected;

    // const char* _heartbeatJSON = "{\"id\": 19, \"type\": \"ping\"}";
};

#endif