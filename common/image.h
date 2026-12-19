// Reading and writing images with the stb_image library.
// Pixels are stored row by row, 3 bytes per pixel (R, G, B).
#pragma once
#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <cstdio>
#include <cstdlib>

// returns NULL if the image can't be opened
unsigned char* loadImage(const char* path, int& width, int& height)
{
    int channels;
    unsigned char* data = stbi_load(path, &width, &height, &channels, 3); // force RGB
    if (data == NULL)
        printf("Could not open image %s\n", path);
    return data;
}

void saveImage(const char* path, unsigned char* data, int width, int height)
{
    if (!stbi_write_png(path, width, height, 3, data, width * 3))
        printf("Could not save image %s\n", path);
}
