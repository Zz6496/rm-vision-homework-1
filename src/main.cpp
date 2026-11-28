#include <opencv2/core.hpp>
// OpenCV 5 moved RotatedRect / minAreaRect into a separate "geometry" module.
// OpenCV 4.x still keeps them in imgproc, so include it only when available.
#if __has_include(<opencv2/geometry/2d.hpp>)
#include <opencv2/geometry/2d.hpp>
#endif
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

// OpenCV HSV uses H in [0, 179], while S and V are in [0, 255].
cv::Mat makeBlueMask(const cv::Mat& hsv) {
    cv::Mat mask;
    cv::inRange(hsv, cv::Scalar(90, 90, 60), cv::Scalar(135, 255, 255), mask);
    return mask;
}

cv::Mat makeRedMask(const cv::Mat& hsv) {
    cv::Mat lowHue;
    cv::Mat highHue;
    cv::Mat mask;

    // Red wraps around the beginning/end of the HSV hue range.
    cv::inRange(hsv, cv::Scalar(0, 90, 60), cv::Scalar(12, 255, 255), lowHue);
    cv::inRange(hsv, cv::Scalar(168, 90, 60), cv::Scalar(179, 255, 255), highHue);
    cv::bitwise_or(lowHue, highHue, mask);
    return mask;
}

void cleanColorMask(cv::Mat& mask) {
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel);
}

std::vector<cv::Rect> findColorRegions(const cv::Mat& mask, double minArea) {
    std::vector<std::vector<cv::Point>> contours;
    cv::Mat contourInput = mask.clone();
    cv::findContours(contourInput, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::Rect> boxes;
    for (const auto& contour : contours) {
        if (cv::contourArea(contour) < minArea) {
            continue;
        }
        boxes.push_back(cv::boundingRect(contour));
    }
    return boxes;
}

void drawBoxes(cv::Mat& image, const std::vector<cv::Rect>& boxes,
               const std::string& label, const cv::Scalar& color) {
    for (const cv::Rect& box : boxes) {
        cv::rectangle(image, box, color, 2, cv::LINE_AA);
        cv::putText(image, label, cv::Point(box.x, std::max(16, box.y - 5)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.45, color, 1, cv::LINE_AA);
    }
}

bool writeImage(const fs::path& path, const cv::Mat& image) {
    if (!cv::imwrite(path.string(), image)) {
        std::cerr << "Failed to write image: " << path.string() << '\n';
        return false;
    }
    return true;
}

bool runTask1(const cv::Mat& source, const fs::path& outputDir) {
    cv::Mat hsv;
    cv::cvtColor(source, hsv, cv::COLOR_BGR2HSV);

    cv::Mat blueMask = makeBlueMask(hsv);
    cv::Mat redMask = makeRedMask(hsv);
    cleanColorMask(blueMask);
    cleanColorMask(redMask);

    // The supplied image has solid rectangles, so a modest area filter removes
    // isolated mask noise while retaining the slanted rectangles.
    const std::vector<cv::Rect> blueBoxes = findColorRegions(blueMask, 40.0);
    const std::vector<cv::Rect> redBoxes = findColorRegions(redMask, 40.0);

    cv::Mat result = source.clone();
    drawBoxes(result, blueBoxes, "blue", cv::Scalar(0, 255, 255)); // yellow in BGR
    drawBoxes(result, redBoxes, "red", cv::Scalar(0, 255, 0));    // green in BGR

    const bool savedBlue = writeImage(outputDir / "task1_blue_mask.png", blueMask);
    const bool savedRed = writeImage(outputDir / "task1_red_mask.png", redMask);
    const bool savedResult = writeImage(outputDir / "task1_result.png", result);

    std::cout << "Task 1: found " << blueBoxes.size() << " blue rectangles and "
              << redBoxes.size() << " red rectangles.\n";
    return savedBlue && savedRed && savedResult;
}

cv::Mat makeLightBarMask(const cv::Mat& hsv) {
    cv::Mat warmLowHue;
    cv::Mat redHighHue;
    cv::Mat mask;

    // Starting range for saturated red/orange light-bar glow in the supplied
    // dark image. These bounds are intentionally centralized for later tuning.
    cv::inRange(hsv, cv::Scalar(0, 55, 130), cv::Scalar(28, 255, 255), warmLowHue);
    cv::inRange(hsv, cv::Scalar(168, 55, 130), cv::Scalar(179, 255, 255), redHighHue);
    cv::bitwise_or(warmLowHue, redHighHue, mask);

    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);
    return mask;
}

double angleFromVerticalDegrees(const cv::RotatedRect& rectangle) {
    cv::Point2f vertices[4];
    rectangle.points(vertices);

    double longestLength = 0.0;
    double angle = 90.0;
    for (int i = 0; i < 4; ++i) {
        const cv::Point2f edge = vertices[(i + 1) % 4] - vertices[i];
        const double length = std::sqrt(edge.x * edge.x + edge.y * edge.y);
        if (length > longestLength) {
            longestLength = length;
            angle = std::atan2(std::abs(edge.x), std::abs(edge.y)) * 180.0 / CV_PI;
        }
    }
    return angle;
}

std::vector<cv::Rect> findLightBars(const cv::Mat& mask) {
    std::vector<std::vector<cv::Point>> contours;
    cv::Mat contourInput = mask.clone();
    cv::findContours(contourInput, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<cv::Rect> boxes;
    for (const auto& contour : contours) {
        if (cv::contourArea(contour) < 18.0) {
            continue;
        }

        const cv::RotatedRect rotated = cv::minAreaRect(contour);
        const double shortSide = std::min(rotated.size.width, rotated.size.height);
        const double longSide = std::max(rotated.size.width, rotated.size.height);
        if (shortSide < 2.0 || longSide < 12.0 || longSide / shortSide < 2.0) {
            continue;
        }

        // The target light bars in this image are mostly vertical or slanted.
        // This removes long horizontal red reflections and background strips.
        if (angleFromVerticalDegrees(rotated) > 55.0) {
            continue;
        }

        cv::Rect box = cv::boundingRect(contour);

        const int padding = 2;
        const int left = std::max(0, box.x - padding);
        const int top = std::max(0, box.y - padding);
        const int right = std::min(mask.cols, box.x + box.width + padding);
        const int bottom = std::min(mask.rows, box.y + box.height + padding);
        boxes.emplace_back(left, top, right - left, bottom - top);
    }
    return boxes;
}

bool runTask2(const cv::Mat& source, const fs::path& outputDir) {
    cv::Mat hsv;
    cv::cvtColor(source, hsv, cv::COLOR_BGR2HSV);

    const cv::Mat mask = makeLightBarMask(hsv);
    const std::vector<cv::Rect> lightBars = findLightBars(mask);

    cv::Mat result = source.clone();
    drawBoxes(result, lightBars, "light bar", cv::Scalar(0, 255, 255)); // yellow in BGR

    const bool savedMask = writeImage(outputDir / "task2_lightbar_mask.png", mask);
    const bool savedResult = writeImage(outputDir / "task2_result.png", result);

    std::cout << "Task 2: found " << lightBars.size() << " individual light bars.\n";
    return savedMask && savedResult;
}

void printUsage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " task1 <input-image> <output-directory>\n"
              << "  " << program << " task2 <input-image> <output-directory>\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 4) {
        printUsage(argv[0]);
        return 2;
    }

    const std::string task = argv[1];
    const fs::path inputPath = argv[2];
    const fs::path outputDir = argv[3];

    cv::Mat source = cv::imread(inputPath.string(), cv::IMREAD_COLOR);
    if (source.empty()) {
        std::cerr << "Could not read input image: " << inputPath.string() << '\n';
        return 1;
    }

    try {
        fs::create_directories(outputDir);
    } catch (const fs::filesystem_error& error) {
        std::cerr << "Could not create output directory: " << error.what() << '\n';
        return 1;
    }

    bool success = false;
    if (task == "task1") {
        success = runTask1(source, outputDir);
    } else if (task == "task2") {
        success = runTask2(source, outputDir);
    } else {
        printUsage(argv[0]);
        return 2;
    }

    return success ? 0 : 1;
}
