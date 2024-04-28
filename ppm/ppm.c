#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include "ppm.h"

#define PPM_ERROR(o, file)                      \
                                                \
        printf("[%s] error: %s\n", file, o);    \
                                                \
        exit(EXIT_FAILURE);

static inline uint8_t ppm_read_byte(FILE *file, uint8_t *out)
{
    int c;

    for (;;)
    {
        c = fgetc(file);

        // skip whitespace
        while (isspace(c))
        {
            c = fgetc(file);
        }

        // a comment, skip the whole line
        if (c == '#')
        {
            while (c != '\n' && c != EOF)
            {
                c = fgetc(file);
            }
        }
        else
        {
            // not a comment, put the character back
            ungetc(c, file);

            break;
        }
    }

    if (c == EOF)
    {
        return 0;
    }

    return (fscanf(file, "%hhu", out) == 1);
}

ppm_t *ppm_decode(const char *path)
{
    FILE *file;
    ppm_t *image;

    file = fopen(path, "rb");

    if (!file)
    {
        PPM_ERROR("could not locate file", path);
    }

    // first byte of each PPM file should be "P"
    if (fgetc(file) != 0x50)
    {
        PPM_ERROR("invalid image format", path);
    }

    // second byte of each PPM file should be either "3" or "6"
    uint8_t file_type = fgetc(file);

    // allocate memory for the image
    image = (ppm_t *) malloc(sizeof(ppm_t));

    ppm_read_byte(file, &image->width);
    ppm_read_byte(file, &image->height);
    ppm_read_byte(file, &image->max_color_value);

    // skip over the single whitespace after max color value
    fgetc(file);

    // allocate memory for the pixel data
    image->data = (ppm_pixel_t *) malloc(image->width * image->height * sizeof(ppm_pixel_t));

    switch (file_type)
    {
        case 0x33:
            for (size_t i = 0; i < image->width * image->height; i++)
            {
                ppm_read_byte(file, &image->data[i].r);
                ppm_read_byte(file, &image->data[i].g);
                ppm_read_byte(file, &image->data[i].b);
            }
        break;

        case 0x36:
            fread(image->data, sizeof(ppm_pixel_t), image->width * image->height, file);
        break;

        default: PPM_ERROR("invalid image format", path);
    }

    // convert each pixel's color model to RGB 0-255
    for (size_t i = 0; i < image->width * image->height; i++)
    {
        image->data[i].r *= (255 / image->max_color_value);
        image->data[i].g *= (255 / image->max_color_value);
        image->data[i].b *= (255 / image->max_color_value);
    }

    fclose(file);

    return image;
}

void ppm_free(ppm_t *image)
{
    free(image->data);
    free(image);
}

void ppm_free_data(ppm_t *image)
{
    free(image->data);

    image->data = NULL;
}
