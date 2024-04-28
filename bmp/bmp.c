#include <stdio.h>
#include <stdlib.h>

#include "bmp.h"

#define BMP_FILE_HEADER_SIZE 14

#define BMP_ERROR(o, file)                      \
                                                \
        printf("[%s] error: %s\n", file, o);    \
                                                \
        exit(EXIT_FAILURE);

// note: bitmap stores pixel data in BGRA order
// note: bitmap stores pixels in a "bottom-up" order (starting a the lower left corner)

// note: bitmaps with a bit depth of 16 use RGB565 or RGB555 color encoding formats
// note: bitmaps with a bit depth of 8 or lower don't use a fixed color table (a use of color palette is required)

bmp_t *bmp_decode(const char *path)
{
    FILE *file;
    bmp_t *image;

    uint32_t dib_header_size;

    // the offset to the start of the pixel array
    uint32_t pixel_array_offset;

    // storage size in bytes,
    // used to determine how much memory to allocate for the pixel data,
    // influenced by the image's bit depth and size
    uint32_t storage_bytes;

    // palette is used only if the image's bit depth is of 8 or lower,
    // since the colors are indexed from that point on
    uint32_t *palette;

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
    fread(&dib_header_size, sizeof(uint32_t), 1, file);
    fread(&image->width, sizeof(uint32_t), 1, file);
    fread(&image->height, sizeof(uint32_t), 1, file);

    fseek(file, 2, SEEK_CUR);
    fread(&image->bit_depth, sizeof(uint16_t), 1, file);

    // 14 bytes (file header) + 16 bytes into DIB header
    fseek(file, BMP_FILE_HEADER_SIZE + 16, SEEK_SET);
    fread(&image->compression, sizeof(uint32_t), 1, file);

    // specifically used for images with a bit depth of 16
    uint32_t red_mask, green_mask, blue_mask;

    // determine whether a 16-bit BMP uses RGB565 or RGB555
    if (image->bit_depth == 16 && image->compression == BI_BITFIELDS)
    {
        fseek(file, BMP_FILE_HEADER_SIZE + dib_header_size, SEEK_SET);
        fread(&red_mask, sizeof(uint32_t), 1, file);
        fread(&green_mask, sizeof(uint32_t), 1, file);
        fread(&blue_mask, sizeof(uint32_t), 1, file);
    }
    else
    {
        // default mask values
        red_mask = 0x7C00;
        green_mask = 0x03E0;
        blue_mask = 0x001F;
    }

    // 6 bits for green
    int is_rgb565 = (green_mask == 0x07E0);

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
        uint8_t b, g, r, a;

        case 1:
            // color palette (2 entries of 4 bytes each)
            palette = (uint32_t *) malloc(2 * sizeof(uint32_t));

            // start of the color palette
            fseek(file, BMP_FILE_HEADER_SIZE + dib_header_size, SEEK_SET);

            for (size_t i = 0; i < 2; i++)
            {
                fread(&b, sizeof(uint8_t), 1, file);
                fread(&g, sizeof(uint8_t), 1, file);
                fread(&r, sizeof(uint8_t), 1, file);
                fread(&a, sizeof(uint8_t), 1, file);

                palette[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }

            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    // 8 pixels per byte
                    uint8_t byte = row[x >> 3];

                    uint8_t bit_position = 7 - (x % 8);

                    // extract the correct bit (most significant first)
                    uint8_t index = (byte >> bit_position) & 0x01;

                    image->data[image->width * (image->height - 1 - y) + x] = palette[index];
                }
            }
        break;

        case 4:
            // color palette (16 entries of 4 bytes each)
            palette = (uint32_t *) malloc(16 * sizeof(uint32_t));

            // start of the color palette
            fseek(file, BMP_FILE_HEADER_SIZE + dib_header_size, SEEK_SET);

            for (size_t i = 0; i < 16; i++)
            {
                uint8_t b, g, r, a;

                fread(&b, sizeof(uint8_t), 1, file);
                fread(&g, sizeof(uint8_t), 1, file);
                fread(&r, sizeof(uint8_t), 1, file);
                fread(&a, sizeof(uint8_t), 1, file);

                palette[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }

            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    // two pixels per byte
                    uint8_t byte = row[x >> 1];

                    // high nibble (first pixel)
                    uint8_t high_nibble = (byte >> 4) & 0x0F;

                    // low nibble (second pixel)
                    uint8_t low_nibble = byte & 0x0F;

                    // extract the correct nibble (half a byte)
                    uint8_t index = (x & 1) ? low_nibble : high_nibble;

                    image->data[image->width * (image->height - 1 - y) + x] = palette[index];
                }
            }
        break;

        case 8:
            // color palette (256 entries of 4 bytes each)
            palette = (uint32_t *) malloc(256 * sizeof(uint32_t));

            // start of the color palette
            fseek(file, BMP_FILE_HEADER_SIZE + dib_header_size, SEEK_SET);

            for (size_t i = 0; i < 256; i++)
            {
                fread(&b, sizeof(uint8_t), 1, file);
                fread(&g, sizeof(uint8_t), 1, file);
                fread(&r, sizeof(uint8_t), 1, file);
                fread(&a, sizeof(uint8_t), 1, file);

                palette[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
            }

            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    // each pixel is 1 byte (index into a palette)
                    uint8_t index = row[x];

                    image->data[image->width * (image->height - 1 - y) + x] = palette[index];
                }
            }
        break;

        case 16:
            for (size_t y = 0; y < image->height; y++)
            {
                uint8_t *row = pixel_data + y * padded_row_bytes;

                for (size_t x = 0; x < image->width; x++)
                {
                    uint16_t pixel = *(uint16_t *) (row + x * 2);

                    // RGB555: 5 bits each
                    // RGB565: 5 bits red, 6 bits green, 5 bits blue

                    b = pixel & 0x1F;
                    g = is_rgb565 ? ((pixel >> 5) & 0x3F) : ((pixel >> 5) & 0x1F);
                    r = is_rgb565 ? ((pixel >> 11) & 0x1F) : ((pixel >> 10) & 0x1F);

                    // scale to 8-bit
                    b = (b << 3) | (b >> 2);
                    g = is_rgb565 ? ((g << 2) | (g >> 4)) : ((g << 3) | (g >> 2));
                    r = (r << 3) | (r >> 2);

                    image->data[image->width * (image->height - 1 - y) + x] = 0xFF000000 | (b << 16) | (g << 8) | r;
                }
            }
        break;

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

void bmp_free(bmp_t *image)
{
    free(image->data);
    free(image);
}

void bmp_free_data(bmp_t *image)
{
    free(image->data);

    image->data = NULL;
}
