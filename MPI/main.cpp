// MPI low pass filter.
// Usage: mpiexec -n <processes> mpi.exe <input image> <output image> <kernel size>
//
// Every process has its own memory, so:
//  1. process 0 reads the image and tells the others its size
//  2. the rows are divided between the processes
//  3. process 0 sends every process its rows + k/2 extra rows above and below
//     (the extra rows are needed to blur the first and last rows of each part)
//  4. every process blurs its rows
//  5. every process sends its result back to process 0, which saves the image
#include <mpi.h>
#include "image.h"
#include "blur.h"

// Gives the rows [start, end) of a process. If the rows can't be divided
// equally, the first processes get one extra row.
void getMyRows(int rank, int processes, int height, int& start, int& end)
{
    int rowsEach = height / processes;
    int extra = height % processes;
    start = rank * rowsEach + std::min(rank, extra);
    end = start + rowsEach + (rank < extra ? 1 : 0);
}

int main(int argc, char* argv[])
{
    MPI_Init(&argc, &argv);
    int rank, processes;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processes);

    const char* inputPath = argc > 1 ? argv[1] : "Data/Input/test.png";
    const char* outputPath = argc > 2 ? argv[2] : "Data/Output/mpi.png";
    int k = argc > 3 ? atoi(argv[3]) : 3;
    if (k < 1 || k % 2 == 0) {
        if (rank == 0) printf("Kernel size must be odd (3, 5, 7, ...)\n");
        MPI_Finalize();
        return 1;
    }
    int r = k / 2;

    // 1. process 0 reads the image and sends the size to everyone
    int size[2]; // width, height
    unsigned char* image = NULL;
    if (rank == 0) {
        image = loadImage(inputPath, size[0], size[1]);
        if (image == NULL)
            size[0] = size[1] = 0; // tells the other processes to stop
        else
            printf("MPI: %s (%dx%d), kernel %dx%d, %d processes\n", inputPath, size[0], size[1], k, k, processes);
    }
    MPI_Bcast(size, 2, MPI_INT, 0, MPI_COMM_WORLD);
    if (size[0] == 0) { // the image could not be opened: every process stops
        MPI_Finalize();
        return 1;
    }
    int width = size[0], height = size[1];
    int rowBytes = width * 3;

    MPI_Barrier(MPI_COMM_WORLD);
    double startTime = MPI_Wtime();

    // 2. my rows, and the part of the image I need (my rows + extra rows)
    int start, end;
    getMyRows(rank, processes, height, start, end);
    int partStart = std::max(start - r, 0);
    int partEnd = std::min(end + r, height);

    // 3. process 0 sends every process its part
    unsigned char* part;
    if (rank == 0) {
        for (int p = 1; p < processes; p++) {
            int pStart, pEnd;
            getMyRows(p, processes, height, pStart, pEnd);
            int from = std::max(pStart - r, 0);
            int to = std::min(pEnd + r, height);
            MPI_Send(image + from * rowBytes, (to - from) * rowBytes, MPI_UNSIGNED_CHAR, p, 0, MPI_COMM_WORLD);
        }
        part = image + partStart * rowBytes; // process 0 already has the whole image
    } else {
        part = new unsigned char[(partEnd - partStart) * rowBytes];
        MPI_Recv(part, (partEnd - partStart) * rowBytes, MPI_UNSIGNED_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    // 4. blur my rows
    unsigned char* result = new unsigned char[(end - start) * rowBytes];
    for (int y = start; y < end; y++)
        blurRow(part, partStart, result + (y - start) * rowBytes, width, height, k, y);

    // 5. send the results to process 0
    if (rank == 0) {
        unsigned char* output = new unsigned char[height * rowBytes];
        std::copy(result, result + (end - start) * rowBytes, output + start * rowBytes);
        for (int p = 1; p < processes; p++) {
            int pStart, pEnd;
            getMyRows(p, processes, height, pStart, pEnd);
            MPI_Recv(output + pStart * rowBytes, (pEnd - pStart) * rowBytes, MPI_UNSIGNED_CHAR, p, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        double ms = (MPI_Wtime() - startTime) * 1000;
        printf("Time: %.3f ms\n", ms);

        saveImage(outputPath, output, width, height);
        stbi_image_free(image);
        delete[] output;
    } else {
        MPI_Send(result, (end - start) * rowBytes, MPI_UNSIGNED_CHAR, 0, 1, MPI_COMM_WORLD);
        delete[] part;
    }

    delete[] result;
    MPI_Finalize();
    return 0;
}
