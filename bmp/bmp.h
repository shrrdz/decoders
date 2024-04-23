#pragma once

#include <stdint.h>

typedef struct bmp_t
{
    uint32_t    size;
    uint32_t    width;
    uint32_t    height;
    uint16_t    bit_depth;
    uint32_t    *data;
} bmp_t;

bmp_t *bmp_decode(const char *path);
