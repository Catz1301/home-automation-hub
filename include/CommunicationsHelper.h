#ifndef __COMMUNICATIONS_HELPER_H
#define __COMMUNICATIONS_HELPER_H
#include "HAWSManager.h"
class CommunicationsHelper {
    public:
    CommunicationsHelper(HAWSManager *hawsManager);
    bool testHTTPConnection(const char *httpLink);
    bool isHAWSConnected();
    uint8_t getConnectionStatus();
    uint8_t getCachedConnectionStatus();
    private:
    HAWSManager *_hawsManager;
    uint8_t _cachedConnectionStatus = 0;
};

#endif