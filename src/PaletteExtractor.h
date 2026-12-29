#pragma once

#include "ColorResult.h"

#include <QString>
#include <vector>

class PaletteExtractor {
public:
    std::vector<ColorResult> extract(const QString& imagePath,
                                     int colorCount,
                                     bool skipPlainEdges) const;

private:
    static bool shouldSkipPixel(int red, int green, int blue, bool skipPlainEdges);
    static int clampColorCount(int requestedCount, int sampleCount);
};
