# CGen

CGen is a small Qt desktop app that finds the dominant colors in an image using OpenCV k-means clustering.

I originally made this as an older C++ project a few years ago. This version I rebuilt is more refined with a cleaner structure, Qt 6, CMake, and a more useful UI.

![CGen App](screenshots/screenshot1.png)

## Functionality

- Opens images with a file picker or drag and drop
- Uses OpenCV k-means clustering to find the most prominent colors
- Orders colors by how much of the image they represent
- Displays each color as a swatch with its hex value, RGB values, and image percentage
- Lets the user choose between 2 and 8 colors
- Optionally ignores near-white or near-black background pixels before clustering
- Copies individual hex colors to the clipboard
- Exports palettes as CSS variables or JSON
- Saves the palette as a PNG swatch

## Tech stack

- C++17
- Qt 6 Widgets
- OpenCV 4
- CMake

## Color extraction approach

CGen loads the image with OpenCV, resizes large images so clustering stays fast, converts the pixels to Lab color space, and runs k-means clustering.

After clustering, it counts how many pixels belong to each cluster. That count is used to rank the colors by prominence, so the largest color groups show first.


## Build on macOS

Install Qt, OpenCV, and CMake first. If Homebrew OpenCV is too heavy on your Mac, a minimal local OpenCV build works too.

```bash
brew install qtbase cmake
```

Then build the app:

```bash
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase);$HOME/Downloads/opencv-minimal/install"
cmake --build .
```

Run it:

```bash
open CGen.app
```

If you build it as a normal executable instead of an app bundle, run:

```bash
./CGen
```

## Build on Linux

Install the needed packages first. Package names vary by distro, but you need Qt 6, OpenCV, and CMake.

```bash
mkdir build
cd build
cmake ..
cmake --build .
./CGen
```

## Notes

The default color count is 4 because that was the original CGen idea. I kept that, but made it adjustable so the app is more useful.
