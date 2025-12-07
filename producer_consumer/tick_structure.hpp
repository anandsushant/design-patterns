#ifndef TICK_STRUCTURE_HPP
#define TICK_STRUCTURE_HPP

#include <cstdint>

enum entity {
    GOGL,
    APL,
    TSLA,
    NVDA
};

struct Tick {
    entity ent;
    double price;
    uint8_t quantity;
};

#endif