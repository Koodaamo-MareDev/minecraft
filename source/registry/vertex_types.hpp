#pragma once
#include <cstdint>
#include <util/unaligned.hpp>

struct __attribute__((packed)) ShortLitIndexed
{
    unaligned<int16_t> x, y, z;
    uint8_t l, i;
    unaligned<float> u, v;
};

struct __attribute__((packed)) ShortLitColored
{
    unaligned<int16_t> x, y, z;
    uint8_t l, r, g, b, a;
    unaligned<float> u, v;
};

struct __attribute__((packed)) FloatLitIndexed
{
    unaligned<float> x, y, z;
    uint8_t l, i;
    unaligned<float> u, v;
};

struct __attribute__((packed)) FloatLitColored
{
    unaligned<float> x, y, z;
    uint8_t l, r, g, b, a;
    unaligned<float> u, v;
};
