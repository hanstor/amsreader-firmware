/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native stand-in for ESP-IDF's ping_sock.h. runPing() follows the loop in
 * esp_ping_thread() (IDF 4.4), with answers from a script instead of a network.
 */
#ifndef _TEST_PING_SOCK_H
#define _TEST_PING_SOCK_H

#include <stdint.h>
#include <string.h>
#include <vector>

typedef int esp_err_t;
#define ESP_OK 0
#define IPADDR_TYPE_V4 0

typedef void* esp_ping_handle_t;

struct esp_ping_config_t {
    uint32_t count;
    struct {
        uint8_t type;
        struct { struct { uint32_t addr; } ip4; } u_addr;
    } target_addr;
};
#define ESP_PING_DEFAULT_CONFIG() { 5, {} }

struct esp_ping_callbacks_t {
    void* cb_args;
    void (*on_ping_success)(esp_ping_handle_t hdl, void* args);
    void (*on_ping_timeout)(esp_ping_handle_t hdl, void* args);
    void (*on_ping_end)(esp_ping_handle_t hdl, void* args);
};

enum esp_ping_profile_t { ESP_PING_PROF_REPLY };

struct PingSession {
    esp_ping_config_t config;
    esp_ping_callbacks_t callbacks;
    bool started;
    uint32_t sent;
    uint32_t received;
};
inline PingSession ping;
inline int openSessions = 0;

inline esp_err_t esp_ping_new_session(const esp_ping_config_t* config, const esp_ping_callbacks_t* callbacks, esp_ping_handle_t* hdl) {
    ping = { *config, *callbacks, false, 0, 0 };
    *hdl = &ping;
    openSessions++;
    return ESP_OK;
}
inline esp_err_t esp_ping_start(esp_ping_handle_t) { ping.started = true; return ESP_OK; }
inline esp_err_t esp_ping_stop(esp_ping_handle_t) { ping.started = false; return ESP_OK; }
inline esp_err_t esp_ping_delete_session(esp_ping_handle_t) { openSessions--; return ESP_OK; }
inline esp_err_t esp_ping_get_profile(esp_ping_handle_t, esp_ping_profile_t, void* data, uint32_t size) {
    memcpy(data, &ping.received, size);
    return ESP_OK;
}

inline void runPing(std::vector<bool> answers) {
    while(ping.started && ping.sent < ping.config.count) {
        bool answered = ping.sent < answers.size() && answers[ping.sent];
        ping.sent++;
        if(answered) {
            ping.received++;
            if(ping.callbacks.on_ping_success) ping.callbacks.on_ping_success(&ping, ping.callbacks.cb_args);
        } else {
            if(ping.callbacks.on_ping_timeout) ping.callbacks.on_ping_timeout(&ping, ping.callbacks.cb_args);
        }
    }
    if(ping.callbacks.on_ping_end) ping.callbacks.on_ping_end(&ping, ping.callbacks.cb_args);
}

#endif
