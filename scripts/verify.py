# Checks that the three programs give correct results:
#  - OpenMP and MPI outputs are exactly the same as the Sequential output
#  - Sequential output is the same as OpenCV's blur (with border replication), +-1
# Run from the LowPassFilter folder:  python scripts/verify.py
import subprocess
import cv2
import numpy as np

MPIEXEC = r"C:\Program Files\Microsoft MPI\Bin\mpiexec.exe"
OUT = "Data/Output/verify_"


def check(image, k, n):
    subprocess.run([r"bin\sequential.exe", image, OUT + "seq.png", str(k)], check=True, capture_output=True)
    subprocess.run([r"bin\openmp.exe", image, OUT + "omp.png", str(k), str(n)], check=True, capture_output=True)
    subprocess.run([MPIEXEC, "-n", str(n), r"bin\mpi.exe", image, OUT + "mpi.png", str(k)], check=True, capture_output=True)

    # the input exactly as our program reads it (a 1x1 kernel changes nothing).
    # JPG decoders differ a little, so OpenCV must blur the same decoded pixels.
    subprocess.run([r"bin\sequential.exe", image, OUT + "input.png", "1"], check=True, capture_output=True)

    seq = cv2.imread(OUT + "seq.png")
    omp = cv2.imread(OUT + "omp.png")
    mpi = cv2.imread(OUT + "mpi.png")
    opencv = cv2.blur(cv2.imread(OUT + "input.png"), (k, k), borderType=cv2.BORDER_REPLICATE)
    diff = np.abs(seq.astype(int) - opencv.astype(int)).max()

    ok = (seq == omp).all() and (seq == mpi).all() and diff <= 1
    print(f"{'PASS' if ok else 'FAIL'}  {image}  k={k}  threads/processes={n}  "
          f"openmp=seq: {(seq == omp).all()}  mpi=seq: {(seq == mpi).all()}  diff from OpenCV: {diff}")
    return ok


# a small random image with odd size to test the borders and uneven row splits
cv2.imwrite(OUT + "random.png", np.random.randint(0, 256, (29, 37, 3), dtype=np.uint8))

tests = [
    (OUT + "random.png", 1, 3), (OUT + "random.png", 5, 4), (OUT + "random.png", 9, 8),
    ("Data/Input/lena.png", 3, 4), ("Data/Input/lena.png", 9, 7), ("Data/Input/lena.png", 15, 16),
    ("Data/Input/test.png", 3, 3), ("Data/Input/test.png", 9, 8), ("Data/Input/test.png", 25, 20),
    ("Data/Input/galaxy.png", 5, 6),
    ("Data/Input/photo_wide.jpg", 9, 20), ("Data/Input/photo_10mp.jpg", 25, 8),
    ("Data/Input/photo_tall.jpg", 9, 12), ("Data/Input/photo_small.jpg", 15, 9),
]
passed = sum(check(img, k, n) for img, k, n in tests)
print(f"\n{passed}/{len(tests)} tests passed")
