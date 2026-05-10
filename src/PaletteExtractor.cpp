#include "PaletteExtractor.h"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {
constexpr int kMaxImageSide = 700;
constexpr int kKMeansAttempts = 4;

cv::Mat resizeForClustering(const cv::Mat& image) {
    const int longestSide = std::max(image.cols, image.rows);
    if (longestSide <= kMaxImageSide) {
        return image.clone();
    }

    // Resize large images so k-means does not waste time on extra pixels.
    const double scale = static_cast<double>(kMaxImageSide) / longestSide;
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    return resized;
}
}

std::vector<ColorResult> PaletteExtractor::extract(const QString& imagePath,
                                                   int colorCount,
                                                   bool skipPlainEdges) const {
    cv::Mat bgrImage = cv::imread(imagePath.toStdString(), cv::IMREAD_COLOR);
    if (bgrImage.empty()) {
        throw std::runtime_error("Could not open this image.");
    }

    bgrImage = resizeForClustering(bgrImage);

    // Lab gives better visual groups than raw RGB.
    cv::Mat labImage;
    cv::cvtColor(bgrImage, labImage, cv::COLOR_BGR2Lab);

    // Keep both versions: Lab for clustering, BGR for final colors.
    std::vector<cv::Vec3b> labPixels;
    std::vector<cv::Vec3b> bgrPixels;
    labPixels.reserve(static_cast<size_t>(labImage.rows * labImage.cols));
    bgrPixels.reserve(static_cast<size_t>(labImage.rows * labImage.cols));

    for (int y = 0; y < labImage.rows; ++y) {
        const auto* labRow = labImage.ptr<cv::Vec3b>(y);
        const auto* bgrRow = bgrImage.ptr<cv::Vec3b>(y);

        for (int x = 0; x < labImage.cols; ++x) {
            const cv::Vec3b& bgr = bgrRow[x];
            const int blue = bgr[0];
            const int green = bgr[1];
            const int red = bgr[2];

            if (shouldSkipPixel(red, green, blue, skipPlainEdges)) {
                continue;
            }

            labPixels.push_back(labRow[x]);
            bgrPixels.push_back(bgr);
        }
    }

    if (labPixels.empty()) {
        throw std::runtime_error("No usable pixels were found.");
    }

    const int k = clampColorCount(colorCount, static_cast<int>(labPixels.size()));

    cv::Mat samples(static_cast<int>(labPixels.size()), 3, CV_32F);

    for (int i = 0; i < samples.rows; ++i) {
        samples.at<float>(i, 0) = labPixels[static_cast<size_t>(i)][0];
        samples.at<float>(i, 1) = labPixels[static_cast<size_t>(i)][1];
        samples.at<float>(i, 2) = labPixels[static_cast<size_t>(i)][2];
    }

    cv::Mat labels;
    cv::Mat centers;
    const cv::TermCriteria criteria(cv::TermCriteria::EPS + cv::TermCriteria::MAX_ITER,
                                    80,
                                    0.4);


    cv::kmeans(samples,
               k,
               labels,
               criteria,
               kKMeansAttempts,
               cv::KMEANS_PP_CENTERS,
               centers);

    // Count labels so the palette is ranked by real coverage.
    std::vector<int> counts(static_cast<size_t>(k), 0);
    std::vector<cv::Vec3d> bgrSums(static_cast<size_t>(k), cv::Vec3d(0, 0, 0));

    for (int i = 0; i < labels.rows; ++i) {
        const int cluster = labels.at<int>(i, 0);
        const cv::Vec3b& bgr = bgrPixels[static_cast<size_t>(i)];

        ++counts[static_cast<size_t>(cluster)];
        bgrSums[static_cast<size_t>(cluster)][0] += bgr[0];
        bgrSums[static_cast<size_t>(cluster)][1] += bgr[1];
        bgrSums[static_cast<size_t>(cluster)][2] += bgr[2];
    }

    std::vector<ColorResult> results;
    results.reserve(static_cast<size_t>(k));

    for (int i = 0; i < k; ++i) {
        const int count = counts[static_cast<size_t>(i)];
        if (count == 0) {
            continue;
        }

        // Average real image pixels.
        const cv::Vec3d avg = bgrSums[static_cast<size_t>(i)] / count;
        QColor color(static_cast<int>(std::round(avg[2])),
                     static_cast<int>(std::round(avg[1])),
                     static_cast<int>(std::round(avg[0])));

        results.push_back(ColorResult{
            color,
            count,
            static_cast<double>(count) / static_cast<double>(labels.rows) * 100.0
        });
    }

    // Most common colors should show up first.
    std::sort(results.begin(), results.end(), [](const ColorResult& left, const ColorResult& right) {
        return left.pixelCount > right.pixelCount;
    });

    return results;
}

bool PaletteExtractor::shouldSkipPixel(int red, int green, int blue, bool skipPlainEdges) {
    if (!skipPlainEdges) {
        return false;
    }

    const int brightness = std::max({red, green, blue});
    const int darkness = std::min({red, green, blue});
    const int spread = brightness - darkness;

    // Cuts out plain white and black backgrounds.
    return (brightness > 245 && spread < 10) || (brightness < 12 && spread < 10);
}

int PaletteExtractor::clampColorCount(int requestedCount, int sampleCount) {
    // Do not ask k-means for more clusters than pixels.
    return std::clamp(requestedCount, 1, std::max(1, sampleCount));
}
