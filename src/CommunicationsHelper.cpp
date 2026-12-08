#include <HTTPClient.h>
#include "WiFiManager.h"
#include <WiFi.h>
#include "CommunicationsHelper.h"

CommunicationsHelper::CommunicationsHelper(HAWSManager *hawsManager) : _hawsManager(hawsManager) {

}

bool CommunicationsHelper::testHTTPConnection(const char *httpLink)
{
    if (WiFiManager::confirmConnection(1))
    {
        HTTPClient http;

        // Specify the target URL
        http.begin(httpLink);
        // http.

        // Send the HTTP GET request
        int httpResponseCode = http.GET();

        if (httpResponseCode == 200)
        {
            Serial.print("HTTP Response code: ");
            Serial.println(httpResponseCode);
            http.end();
            return true;
        }
        else
        {
            Serial.print("Error code: ");
            Serial.println(httpResponseCode);
            http.end();
            return false;
        }
    }
    return false; // implies server offline, when we're offline
}

bool CommunicationsHelper::isHAWSConnected() {
    return _hawsManager->isConnected();
}

uint8_t CommunicationsHelper::getConnectionStatus() {
    bool wifiConnected = WiFi.isConnected();
    bool whiskers_one = testHTTPConnection("http://whiskers.one");
    bool catz_wtf = testHTTPConnection("http://catz.wtf");
    bool HAWSConnected = _hawsManager->isConnected();
    uint8_t result = 0;
    if (wifiConnected)
        result |= 0b1000;
    if (whiskers_one)
        result |= 0b0100;
    if (catz_wtf)
        result |= 0b0010;
    if (HAWSConnected)
        result |= 0b0001;
    /* Serial.print("[CommunicationsHelper] wifiConnected ");
    Serial.println(wifiConnected);
    Serial.print("[CommunicationsHelper] whiskers_one ");
    Serial.println(whiskers_one);
    Serial.print("[CommunicationsHelper] catz_wtf ");
    Serial.println(catz_wtf);
    Serial.print("[CommunicationsHelper] hawsConnected ");
    Serial.println(HAWSConnected);
    Serial.print("[CommunicationsHelper] result: ");
    Serial.println(result); */
    _cachedConnectionStatus = result;
    return result;
}

uint8_t CommunicationsHelper::getCachedConnectionStatus()
{
    return _cachedConnectionStatus;
}