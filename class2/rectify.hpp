#pragma once

#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

inline int rectifyImage(int argc, char** argv, bool book)
{
    std::string input = book ? "../book.jpg" : "../portrait.jpg";
    bool showWindow = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--no-window") showWindow = false;
        else input = argv[i];
    }
    cv::Mat image = cv::imread(input);
    if (image.empty()) {
        std::cerr << "Cannot read image: " << input << '\n';
        return 1;
    }

    cv::Mat hsv, mask;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
    if (book)
        cv::inRange(hsv, cv::Scalar(80, 55, 25), cv::Scalar(135, 255, 255), mask);
    else
        cv::inRange(hsv, cv::Scalar(0, 35, 25), cv::Scalar(179, 255, 255), mask);
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(13, 13));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    if (contours.empty()) {
        std::cerr << "No foreground contour detected.\n";
        return 1;
    }
    auto largest = std::max_element(contours.begin(), contours.end(),
        [](const std::vector<cv::Point>& a, const std::vector<cv::Point>& b) {
            return cv::contourArea(a) < cv::contourArea(b);
        });
    if (cv::contourArea(*largest) < image.total() * 0.1) {
        std::cerr << "Foreground region is too small to identify the image boundary.\n";
        return 1;
    }
    std::vector<cv::Point> hull, polygon;
    cv::convexHull(*largest, hull);
    cv::approxPolyDP(hull, polygon, 0.02 * cv::arcLength(hull, true), true);
    if (polygon.size() != 4 || !cv::isContourConvex(polygon)) {
        std::cerr << "Could not detect four boundary corners.\n";
        return 1;
    }

    std::sort(polygon.begin(), polygon.end(),
        [](const cv::Point& a, const cv::Point& b) { return a.y < b.y; });
    if (polygon[0].x > polygon[1].x) std::swap(polygon[0], polygon[1]);
    if (polygon[2].x > polygon[3].x) std::swap(polygon[2], polygon[3]);
    const std::vector<cv::Point2f> corners = {
        cv::Point2f(polygon[0]), cv::Point2f(polygon[1]),
        cv::Point2f(polygon[3]), cv::Point2f(polygon[2])
    };
    const int width = cvRound(std::max(cv::norm(corners[1] - corners[0]),
                                       cv::norm(corners[2] - corners[3])));
    const int height = cvRound(std::max(cv::norm(corners[3] - corners[0]),
                                        cv::norm(corners[2] - corners[1])));
    if (width < 2 || height < 2) {
        std::cerr << "Detected boundary is too small.\n";
        return 1;
    }
    const std::vector<cv::Point2f> destination = {
        {0, 0}, {static_cast<float>(width - 1), 0},
        {static_cast<float>(width - 1), static_cast<float>(height - 1)},
        {0, static_cast<float>(height - 1)}
    };
    const cv::Mat transform = cv::getPerspectiveTransform(corners, destination);
    cv::Mat result;
    cv::warpPerspective(image, result, transform, cv::Size(width, height),
                        cv::INTER_LINEAR, cv::BORDER_REPLICATE);
    if (!book) {
        const int margin = std::min(std::max(1, cvRound(std::min(width, height) * 0.008)),
                                    (std::min(width, height) - 1) / 2);
        result = result(cv::Rect(margin, margin, width - 2 * margin, height - 2 * margin)).clone();
    }

    cv::Mat marked = image.clone();
    const int thickness = std::max(2, image.cols / 400);
    for (size_t i = 0; i < corners.size(); ++i) {
        cv::line(marked, corners[i], corners[(i + 1) % corners.size()],
                 cv::Scalar(0, 255, 255), thickness, cv::LINE_AA);
        cv::circle(marked, corners[i], thickness * 3, cv::Scalar(0, 0, 255), -1);
    }
    const std::string prefix = book ? "exercise6" : "exercise5";
    const std::string output = prefix + "_rectified.png";
    const std::string cornersOutput = prefix + "_corners.png";
    if (!cv::imwrite(output, result) || !cv::imwrite(cornersOutput, marked)) {
        std::cerr << "Cannot save output images.\n";
        return 1;
    }
    std::cout << "Saved: " << output << ", " << cornersOutput
              << " (" << result.cols << " x " << result.rows << ")\n";
    if (showWindow) {
        cv::imshow("Detected corners", marked);
        cv::imshow("Rectified", result);
        cv::waitKey(0);
    }
    return 0;
}
