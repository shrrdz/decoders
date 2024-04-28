#pragma once

#include <stdint.h>

typedef struct bmp_t
{
    uint32_t    size;
    uint32_t    width;
    uint32_t    height;
    uint16_t    bit_depth;
    uint16_t    compression;
    uint32_t    *data;
} bmp_t;

typedef enum bmp_compression
{
    BI_RGB              = 0,
    BI_RLE8             = 1,
    BI_RLE4             = 2,
    BI_BITFIELDS        = 3,
    BI_JPEG             = 4,
    BI_PNG              = 5,
    BI_ALPHABITFIELDS   = 6,
    BI_CMYK             = 11,
    BI_CMYKRLE8         = 12,
    BI_CMYKRLE4         = 13,
} bmp_compression;

bmp_t *bmp_decode(const char *path);

void bmp_free(bmp_t *image);
void bmp_free_data(bmp_t *image);
