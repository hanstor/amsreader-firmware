/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 */

#ifndef _BOUNDEDWIFICLIENT_H
#define _BOUNDEDWIFICLIENT_H

#if defined(ESP32)
#include <WiFiClient.h>
#include "BoundedSend.h"
#include "WriteBatch.h"

// A WiFiClient whose write() gives up after a fixed time instead of blocking
// for as long as the link trickles (see BoundedSend.h). While a write blocks,
// the main loop does not read the HAN port. A write that does not complete
// closes the socket, so the MQTT client reconnects instead of continuing a
// stream with half a packet in it.
class BoundedWiFiClient : public WiFiClient {
public:
    void setWriteTimeout(uint32_t ms) {
        writeTimeoutMs = ms;
    }

    size_t write(const uint8_t *buf, size_t size) override {
        return batch.write(buf, size, [this](const uint8_t* b, size_t n) { return send(b, n); });
    }

    // Writes between these two are collected and sent as full segments, which
    // keeps the radio on for a shorter time than one segment per MQTT message
    void beginBatch() {
        batch.begin();
    }

    void endBatch() {
        batch.end([this](const uint8_t* b, size_t n) { return send(b, n); });
    }

    void stop() override {
        // Empty unless a batch is open, for instance with a DISCONNECT in it
        batch.flush([this](const uint8_t* b, size_t n) { return boundedWrite(b, n); });
        WiFiClient::stop();
    }

    using WiFiClient::write;

private:
    uint32_t writeTimeoutMs = 1000;
    WriteBatch<CONFIG_LWIP_TCP_MSS> batch;

    size_t boundedWrite(const uint8_t* buf, size_t size) {
        // Not connected(): it peeks the socket and reads errno left by other calls
        if(fd() < 0) return 0;
        bool failed;
        return boundedSend(fd(), buf, size, writeTimeoutMs, &failed);
    }

    size_t send(const uint8_t* buf, size_t size) {
        size_t sent = boundedWrite(buf, size);
        if(sent < size) {
            batch.discard();
            stop();
        }
        return sent;
    }
};
#endif

#endif
