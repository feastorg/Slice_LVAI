// Host stand-in: the sketch only joins the bus.
#pragma once
#include <stdint.h>
struct TwoWire
{
    void begin(uint8_t) {}
};
inline TwoWire Wire;
