// Image files read into memory, for the engine and the renderers
// (docs/decisions/0027-renderer-boundary.md).

#ifndef IMAGE_FILES_H
#define IMAGE_FILES_H

#include "../game/q_shared.h"

// Reads a TGA file into Z_Malloc'd 32-bit RGBA. *pic is NULL when the file does not
// exist; a file with a format error is an ERR_DROP. Returns the file's length.
int LoadTGA(const char *name, byte **pic, int *width, int *height);

// Reads an image as 32-bit RGBA, whatever the extension given: the .jpg, else the .png,
// else the .tga of that name. A leading '$' is ignored. Returns whether one was found.
int R_LoadImage(const char *shortname, byte **pic, int *width, int *height);

// Reads a data image, 8 bits per pixel, as terrain height and density maps are stored:
// the .png, else the .tga of that name.
void R_LoadDataImage(const char *name, byte **pic, int *width, int *height);

// Turns an image upside down in place.
void R_InvertImage(byte *data, int width, int height, int depth);

// Resamples an image to another size with a Lanczos-3 filter.
void R_Resample(byte *source, int swidth, int sheight, byte *dest, int dwidth, int dheight,
                int components);

#endif // IMAGE_FILES_H
