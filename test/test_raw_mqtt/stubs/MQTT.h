/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native shim, only what RawMqttHandler uses.
 */
#ifndef _TEST_MQTT_H
#define _TEST_MQTT_H

#include <string>
#include <vector>
#include <Arduino.h>

typedef int lwmqtt_err_t;

struct Message {
    std::string topic;
    std::string payload;
    bool retained;
    bool batched;
};

inline std::vector<Message> messages;
inline bool batchOpen = false;

class MQTTClient {
public:
    MQTTClient(int) {}
    void dropOverflow(bool) {}
    bool loop() { return true; }
    bool publish(const String& topic, const String& payload, bool retained = false, int qos = 0) {
        messages.push_back({ topic.c_str(), payload.c_str(), retained, batchOpen });
        return true;
    }
};

class WiFiClient {
public:
    void stop() {}
};

class WiFiClientSecure : public WiFiClient {};

struct WiFiClass {
    String macAddress() { return String("00:11:22:33:44:55"); }
};
inline WiFiClass WiFi;

#endif
