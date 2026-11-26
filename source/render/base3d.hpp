#pragma once
#include <cstdint>

constexpr uint8_t BASE3D_POS_FRAC_BITS = 5;

constexpr float TEXTURE_PIXEL_SIZE = 1.0f / 256.0f;
constexpr float TEXTURE_BLOCK_SIZE = 1.0f / 16.0f;

constexpr float TEXTURE_X(uint32_t x) { return TEXTURE_BLOCK_SIZE * (x & 15); }
constexpr float TEXTURE_Y(uint32_t y) { return TEXTURE_BLOCK_SIZE * ((y >> 4) & 15); }
constexpr float TEXTURE_NX(uint32_t x) { return TEXTURE_X(x); }
constexpr float TEXTURE_NY(uint32_t y) { return TEXTURE_Y(y); }
constexpr float TEXTURE_PX(uint32_t x) { return TEXTURE_X(x) + TEXTURE_BLOCK_SIZE; }
constexpr float TEXTURE_PY(uint32_t y) { return TEXTURE_Y(y) + TEXTURE_BLOCK_SIZE; }