# Decoders
A collection of dependency-free file decoders of various formats.

## Supported formats
The list of currently suppported file formats:

- **Bitmap** (.bmp)
- **Portable Pixmap** (.ppm)

## Example Usage
```cpp
#include <bmp.h>
#include <stdint.h>

int main(int argc, char *argv[])
{
    size_t x = /* ... */, y = /* ... */;
    uint32_t pixel;

    uint32_t width, height;
    uint16_t bit_depth, compression;

    // read the image data
    bmp_t *image = bmp_decode("path/to/image.bmp");

    // access the image attributes
    width       = image->width;
    height      = image->height;
    bit_depth   = image->bit_depth;
    compression = image->compression;

    // access a specific pixel of the image
    pixel = image->data[y * image->width + x];

    // free the memory allocated to the image
    ppm_free(image);

    return 0;
}
```

## References
- [BMP File Format](https://en.wikipedia.org/wiki/BMP_file_format)
- [PPM File Format](https://en.wikipedia.org/wiki/Netpbm)
