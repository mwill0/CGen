# CGen

Drop a photo into CGen to pull out a palette of two to eight colors. Click **Copy** next to a swatch to copy its hex value, or export the palette as CSS variables, JSON or a PNG.

![The CGen window with the source image and its extracted palette](screenshots/screenshot1.png)

## What the percentages mean

A white border can take up most of an image. Turn on the filter to exclude near-white and near-black pixels. It applies across the whole image, so a white shirt can disappear from the palette along with the border.

[PaletteExtractor.cpp](src/PaletteExtractor.cpp) scales the longest side to at most 700 pixels. OpenCV groups the remaining pixels with k-means in Lab space. CGen averages the original BGR values within each group for display, then sorts by pixel count. Each percentage is the group's share of the pixels used for clustering. If very few pixels remain, the palette can have fewer entries than requested.

## Build

Use a C++17 compiler, CMake 3.21 or newer, Qt 6 Core and Widgets, and OpenCV with `core`, `imgproc` and `imgcodecs`. Run the commands from the repository root.

### macOS with Homebrew

```sh
brew install cmake qtbase opencv
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase);$(brew --prefix opencv)"
cmake --build build
open build/CGen.app
```

### Linux

With the Qt 6 and OpenCV development packages installed, run

```sh
cmake -S . -B build
cmake --build build
./build/CGen
```

For custom installations, set `Qt6_DIR` and `OpenCV_DIR` to the directories containing their CMake package files.

## Check an export

Open an image, choose seven colors and save a PNG. The last swatch should reach the right edge. Try opening an unreadable image, then export JSON. If the original preview is still visible, the JSON should name that original file.
