#include <stdio.h>
#include <stdlib.h>

#include "bmp.h"

#define BMP_ERROR(o, file)                      \
                                                \
        printf("[%s] error: %s\n", file, o);    \
                                                \
        exit(EXIT_FAILURE);

// note: bitmap stores pixel data in BGRA order
// note: bitmap stores pixels in a "bottom-up" order (starting a the lower left corner)

bmp_t *bmp_decode(const char *path)
{
    FILE *file;
    bmp_t *image;

    // the offset to the start of the pixel array
    uint32_t pixel_array_offset;

    // storage size in bytes,
    // used to determine how much memory to allocate for the pixel data,
    // influenced by the image's bit depth and size
    uint32_t storage_bytes;

    file = fopen(path, "rb");

    if (!file)
    {
        BMP_ERROR("could not locate file", path);
    }

    // first two bytes of each BMP file should be "BM"
    if (fgetc(file) != 0x42 || fgetc(file) != 0x4D)
    {
        BMP_ERROR("first two bytes in the file's header are not 'BM'", path);
    }

    // allocate memory for the image
    image = (bmp_t *) malloc(sizeof(bmp_t));

    fread(&image->size, sizeof(uint32_t), 1, file);

    fseek(file, 4, SEEK_CUR);
    fread(&pixel_array_offset, sizeof(uint32_t), 1, file);

    fseek(file, 4, SEEK_CUR);
    fread(&image->width, sizeof(uint32_t), 1, file);
    fread(&image->height, sizeof(uint32_t), 1, file);

    fseek(file, 2, SEEK_CUR);
    fread(&image->bit_depth, sizeof(uint16_t), 1, file);

    // bits per row
    uint32_t row_bits = image->width * image->bit_depth;

    // bytes per row (adding 7 ensures ceiling division)
    uint32_t row_bytes = (row_bits -1) >> 3;

    // round row size up to the nearest multiple of 4,
    // since each row of pixel data in a BMP file must be aligned to 4-byte boundaries
    uint32_t padded_row_bytes = (row_bytes + 3) & ~3;

    // total storage size including padding
    storage_bytes = padded_row_bytes * image->height;

    // allocate memory for the raw pixel data
    uint8_t *pixel_data = (uint8_t *) malloc(storage_bytes);

    if (!pixel_data)
    {
        BMP_ERROR("failed to allocate memory for the raw pixel data", path);
    }

    fseek(file, pixel_array_offset, SEEK_SET);
    fread(pixel_data, sizeof(uint8_t), storage_bytes, file);

    // allocate memory for the processed pixel data
    image->data = (uint32_t *) malloc(image->width * image->height * sizeof(uint32_t));

    if (!image->data)
    {
        BMP_ERROR("failed to allocate memory for the processed pixel data", path);
    }

    // decode depending on the bit depth of the image
    switch (image->bit_depth)
    {
        // TODO: add suport for bit depths of: 16, 8, 4, 1
        // bitmaps with a bit depth of 16 use RGB565 or RGB555 color encoding formats
        // bitmaps with a bit depth of 8 or lower don't use a fixed color table (a use of color palette is required)

        uint8_t b, g, r, a;

        case 24:
            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    b = row[x * 3 + 0];
                    g = row[x * 3 + 1];
                    r = row[x * 3 + 2];

                    image->data[image->width * (image->height - 1 - y) + x] = 0xFF000000 | (b << 16) | (g << 8) | r;
                }
            }
        break;

        case 32:
            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    b = row[x * 4 + 0];
                    g = row[x * 4 + 1];
                    r = row[x * 4 + 2];
                    a = row[x * 4 + 3];

                    image->data[image->width * (image->height - 1 - y) + x] = (a << 24) | (b << 16) | (g << 8) | r;
                }
            }
        break;

        default: BMP_ERROR("unsupported bit depth", path);
    }

    fclose(file);

    return image;
}
