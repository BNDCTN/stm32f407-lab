# Tools

## image_to_rgb565.py

Converts a PNG, JPEG or BMP image to the format of `St7789_DrawImage()`: RGB565, high byte first, row by row. Needs Python 3.10 or newer.

Install once, from the root of the repository:

```
python -m pip install -r Tools/requirements.txt
```

Convert:

```
python Tools/image_to_rgb565.py photo.jpg -o Applications/MediaViewer/images/photo.h
```

| Option | Meaning | Default |
|---|---|---|
| `-o FILE.h` | C header to write | required |
| `--bin FILE.bin` | also write the raw pixels, without a header (for the microSD card) | off |
| `--width`, `--height` | output size, up to 240x320 | 240x280 |
| `--mode contain` | the whole image, bars at the sides | yes |
| `--mode cover` | no bars, the edges are cut | |
| `--background COLOR` | bars and transparent pixels: a name or `"#RRGGBB"` | black |
| `--name NAME` | name of the C array | `image_` + file name |

Both modes keep the proportions.

Draw it:

```c
#include "images/photo.h"

St7789_DrawImage(&display, 0U, 20U, IMAGE_PHOTO_WIDTH, IMAGE_PHOTO_HEIGHT,
                 image_photo, IMAGE_PHOTO_SIZE);
```

- **y = 20:** the panel shows 240x280 of the 240x320 controller memory. On most such panels the visible part starts at row 20. If the picture is shifted, change this number.
- Include the header in one `.c` file only: the array is `static`, so every file gets its own copy.
- A 240x280 image takes 134400 bytes of the 1 MB flash.
