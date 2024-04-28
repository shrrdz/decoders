#pragma once

#include <stdint.h>

typedef struct ppm_pixel_t
{
    uint8_t r, g, b;
} ppm_pixel_t;

typedef struct ppm_t
{
    uint8_t width;
    uint8_t height;
    uint8_t max_color_value;

    ppm_pixel_t *data;
}
ppm_t;

ppm_t *ppm_decode(const char *path);

void ppm_free(ppm_t *image);
void ppm_free_data(ppm_t *image);
