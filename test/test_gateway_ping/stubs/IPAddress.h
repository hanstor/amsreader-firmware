/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 *
 * Native shim. IPAddress only carries the address here.
 */
#ifndef _TEST_IPADDRESS_H
#define _TEST_IPADDRESS_H

#include <stdint.h>

class IPAddress {
public:
    IPAddress(uint32_t address) : address(address) {}
    operator uint32_t() const { return address; }

private:
    uint32_t address;
};

#endif
