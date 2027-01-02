/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 */

#ifndef _WRITEBATCH_H
#define _WRITEBATCH_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Collects small writes between begin() and end(), so they leave as few full
// segments instead of one each. Outside a batch, writes go straight through.
// send(buf, size) returns the number of bytes sent. Less than size means the
// stream is unusable, and whatever was buffered is dropped.
template<size_t SIZE>
class WriteBatch {
public:
    void begin() {
        active = true;
    }

    template<typename Send>
    bool end(Send send) {
        active = false;
        return flush(send);
    }

    template<typename Send>
    bool flush(Send send) {
        size_t size = length;
        length = 0;
        return size == 0 || send(buffer, size) == size;
    }

    void discard() {
        length = 0;
    }

    template<typename Send>
    size_t write(const uint8_t* buf, size_t size, Send send) {
        if(!active) return send(buf, size);

        size_t taken = 0;
        while(taken < size) {
            size_t n = size - taken;
            if(n > SIZE - length) n = SIZE - length;
            memcpy(buffer + length, buf + taken, n);
            length += n;
            taken += n;
            if(length == SIZE && !flush(send)) return 0;
        }
        return size;
    }

private:
    uint8_t buffer[SIZE];
    size_t length = 0;
    bool active = false;
};

#endif
