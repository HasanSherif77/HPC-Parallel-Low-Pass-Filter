# Makes bigger test images from test.png (2x and 4x larger) so the
# difference between sequential and parallel is easier to see.
# Run from the LowPassFilter folder:  python scripts/make_large_images.py
import cv2

image = cv2.imread("Data/Input/test.png")
cv2.imwrite("Data/Input/large_4k.png", cv2.resize(image, None, fx=2, fy=2))  # 4000 x 3912
cv2.imwrite("Data/Input/large_8k.png", cv2.resize(image, None, fx=4, fy=4))  # 8000 x 7824
print("done")
