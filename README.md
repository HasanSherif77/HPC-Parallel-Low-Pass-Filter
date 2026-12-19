# Parallel Low Pass Filter (Blurring)

**Team:** Hasan Sherif (23P0017), Habiba El Sabaa (23P0103), Jana Ehab (23P0105),
Nada Gamal (2300639), Omar Fouad (23P0146)

The low pass filter blurs an image. Every pixel becomes the average of the k x k pixels
around it, which is the same as convolving with a kernel where every value is 1/(k*k).
For pixels on the border we use border replication (the nearest edge pixel is repeated).
The kernel size k can be any odd number (3, 5, 7, ...). The images are processed in colour (R, G, B).

## Files
| File | What it does |
|---|---|
| `common/blur.h` | `blurRow()`: blurs one row of the image (used by all three versions) |
| `common/image.h` | `loadImage()` / `saveImage()` using the stb_image library |
| `Sequential/main.cpp` | blurs all rows one after another |
| `OpenMP/main.cpp` | same loop with `#pragma omp parallel for`: the threads share the rows |
| `MPI/main.cpp` | process 0 splits the image into parts, sends them, and collects the results |
| `scripts/` | `verify.py` (checks the results), `benchmark.ps1` (measures times), `plot.py` (charts), `make_large_images.py` |
| `Data/Input` | test images: lena.png, test.png, galaxy.png (colour, from the project description), 4 colour photos (photo_*.jpg), large_4k.png, large_8k.png. Sources in `SOURCES.txt` |

## Build
Needs Visual Studio 2022 (C++ tools) and MS-MPI (runtime + SDK).
- VS Code: **Ctrl+Shift+B**
- Command line: `build.bat` (or `build.bat gcc` to use g++)
- Visual Studio: open `LowPassFilter.sln`, choose Release x64, then Build

## Run
```
bin\sequential.exe Data/Input/test.png Data/Output/sequential.png 9
bin\openmp.exe     Data/Input/test.png Data/Output/openmp.png 9 8        (8 threads)
mpiexec -n 8 bin\mpi.exe Data/Input/test.png Data/Output/mpi.png 9      (8 processes)
```
The arguments are: input image, output image, kernel size, and (OpenMP only) the number of threads.
The printed time covers only the blurring, not reading or saving the image.
For MPI it also includes sending and receiving the image parts.

## How the MPI version works
1. Process 0 reads the image and sends its width and height to all processes (`MPI_Bcast`).
2. The rows are divided between the processes. If they don't divide equally, the first processes get one extra row.
3. Process 0 sends every process its rows plus k/2 extra rows above and below (`MPI_Send`).
   The extra rows are needed to blur the first and last rows of each part.
4. Every process blurs its own rows.
5. Every process sends its result back to process 0 (`MPI_Send` / `MPI_Recv`), which saves the image.

## Testing and charts
```
python scripts/verify.py
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1
python scripts/plot.py
```
`verify.py` checks that OpenMP and MPI give exactly the same image as Sequential, and that
Sequential matches OpenCV's `cv2.blur`. `benchmark.ps1` saves all times to `results.csv`,
and `plot.py` makes the charts in `Data/Output/charts`.
