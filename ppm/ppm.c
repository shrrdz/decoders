#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include "ppm.h"

#define PPM_ERROR(o, file)                      \
                                                \
        printf("[%s] error: %s\n", file, o);    \
                                                \
        exit(EXIT_FAILURE);

static inline void ppm_skip_comments(FILE *file)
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

            return;
        }
    }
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

    // first two bytes of each PPM P6 file should be "P6"
    if (fgetc(file) != 0x50 || fgetc(file) != 0x36)
    {
        PPM_ERROR("invalid image format (only PPM P6 is supported)", path);
    }

    // allocate memory for the image
    image = (ppm_t *) malloc(sizeof(ppm_t));

    ppm_skip_comments(file);

    fscanf(file, "%hhu %hhu", &image->width, &image->height);
    fscanf(file, "%hhu", &image->max_color_value);

    // skip over the single whitespace after max color value
    fgetc(file);

    // allocate memory for the pixel data
    image->data = (ppm_pixel_t *) malloc(image->width * image->height * sizeof(ppm_pixel_t));

    fread(image->data, sizeof(ppm_pixel_t), image->width * image->height, file);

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
