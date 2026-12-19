// The low pass filter. The kernel is k x k with every value = 1/(k*k),
// so applying it is the same as taking the average of the k x k neighbours.
// Border pixels use border replication: a neighbour outside the image is
// replaced by the nearest pixel on the edge.
#pragma once
#include <algorithm>

// Blurs one row (y) of the image and writes it to outRow.
// "in" holds the image rows starting from row number inStartRow
// (0 for the whole image; MPI processes only have a part of the image).
void blurRow(const unsigned char* in, int inStartRow, unsigned char* outRow,
             int width, int height, int k, int y)
{
    int r = k / 2;
    int count = k * k;

    for (int x = 0; x < width; x++) {
        int sumR = 0, sumG = 0, sumB = 0;

        for (int dy = -r; dy <= r; dy++) {
            int row = std::min(std::max(y + dy, 0), height - 1); // border replication
            const unsigned char* rowPtr = in + (row - inStartRow) * width * 3;

            for (int dx = -r; dx <= r; dx++) {
                int col = std::min(std::max(x + dx, 0), width - 1);
                sumR += rowPtr[col * 3];
                sumG += rowPtr[col * 3 + 1];
                sumB += rowPtr[col * 3 + 2];
            }
        }

        // average with rounding
        outRow[x * 3]     = (sumR + count / 2) / count;
        outRow[x * 3 + 1] = (sumG + count / 2) / count;
        outRow[x * 3 + 2] = (sumB + count / 2) / count;
    }
}
