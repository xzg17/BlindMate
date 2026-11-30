#ifndef _TABLE_HPP_
#define _TABLE_HPP_
#include "config.hpp"
#if USE_WALL
#include "table_wall.hpp"
#else
#include "table_nonwall.hpp"
#endif

std::size_t fmix64(std::size_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}

#endif