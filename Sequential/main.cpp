// Sequential low pass filter.
// Usage: sequential.exe <input image> <output image> <kernel size>
#include <chrono>
#include "image.h"
#include "blur.h"

int main(int argc, char* argv[])
{
    const char* inputPath = argc > 1 ? argv[1] : "Data/Input/test.png";
    const char* outputPath = argc > 2 ? argv[2] : "Data/Output/sequential.png";
    int k = argc > 3 ? atoi(argv[3]) : 3;
    if (k < 1 || k % 2 == 0) {
        printf("Kernel size must be odd (3, 5, 7, ...)\n");
        return 1;
    }

    int width, height;
    unsigned char* input = loadImage(inputPath, width, height);
    if (input == NULL) return 1;
    unsigned char* output = new unsigned char[width * height * 3];
    printf("Sequential: %s (%dx%d), kernel %dx%d\n", inputPath, width, height, k, k);

    auto start = std::chrono::high_resolution_clock::now();

    for (int y = 0; y < height; y++)
        blurRow(input, 0, output + y * width * 3, width, height, k, y);

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    printf("Time: %.3f ms\n", ms);

    saveImage(outputPath, output, width, height);
    stbi_image_free(input);
    delete[] output;
    return 0;
}
