#pragma once

#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

struct Segment {
    cv::Point2f a, b;
    float offset;
};

struct LineGroup {
    std::vector<cv::Point2f> points;
    float offset = 0;
    cv::Point2f a, b;
    float length = 0;
};

inline void fitGroup(LineGroup& group, const cv::Point2f& axis)
{
    cv::Vec4f fitted;
    cv::fitLine(group.points, fitted, cv::DIST_L2, 0, 0.01, 0.01);
    cv::Point2f direction(fitted[0], fitted[1]);
    if (direction.dot(axis) < 0) direction *= -1;
    const cv::Point2f center(fitted[2], fitted[3]);
    float low = 1e9f, high = -1e9f;
    for (const auto& point : group.points) {
        const float t = (point - center).dot(direction);
        low = std::min(low, t);
        high = std::max(high, t);
    }
    group.a = center + low * direction;
    group.b = center + high * direction;
    group.length = high - low;
}

inline std::vector<LineGroup> groupSegments(std::vector<Segment> segments,
                                            const cv::Point2f& axis, float tolerance)
{
    std::sort(segments.begin(), segments.end(),
              [](const Segment& a, const Segment& b) { return a.offset < b.offset; });
    std::vector<LineGroup> groups;
    for (const auto& segment : segments) {
        if (groups.empty() || std::abs(segment.offset - groups.back().offset) > tolerance) {
            groups.emplace_back();
            groups.back().offset = segment.offset;
        }
        auto& group = groups.back();
        group.points.push_back(segment.a);
        group.points.push_back(segment.b);
        float sum = 0;
        const cv::Point2f normal(-axis.y, axis.x);
        for (const auto& point : group.points) sum += point.dot(normal);
        group.offset = sum / static_cast<float>(group.points.size());
    }
    for (auto& group : groups) fitGroup(group, axis);
    return groups;
}

inline int runLineExercise(int argc, char** argv, bool extended)
{
    std::string input = "../part.jpg";
    bool showWindow = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--no-window") showWindow = false;
        else input = argv[i];
    }
    const cv::Mat source = cv::imread(input);
    if (source.empty()) {
        std::cerr << "Cannot read image: " << input << '\n';
        return 1;
    }

    // The supplied source is only 108 x 48 pixels; enlarge before edge detection.
    const double scale = std::max(1.0, 432.0 / source.cols);
    cv::Mat image, gray, edges;
    cv::resize(source, image, cv::Size(), scale, scale, cv::INTER_CUBIC);
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(5, 5), 0);
    cv::Canny(gray, edges, 40, 100);

    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(edges, lines, 1, CV_PI / 180, 28,
                    image.cols * 0.055, image.cols * 0.025);
    if (lines.empty()) {
        std::cerr << "No line segments detected.\n";
        return 1;
    }
    auto longest = std::max_element(lines.begin(), lines.end(), [](const cv::Vec4i& a, const cv::Vec4i& b) {
        return cv::norm(cv::Point(a[2] - a[0], a[3] - a[1])) <
               cv::norm(cv::Point(b[2] - b[0], b[3] - b[1]));
    });
    cv::Point2f axis(static_cast<float>((*longest)[2] - (*longest)[0]),
                     static_cast<float>((*longest)[3] - (*longest)[1]));
    axis *= 1.0f / static_cast<float>(cv::norm(axis));
    const cv::Point2f normal(-axis.y, axis.x);
    std::vector<Segment> parallel, perpendicular;
    for (const auto& line : lines) {
        const cv::Point2f a(static_cast<float>(line[0]), static_cast<float>(line[1]));
        const cv::Point2f b(static_cast<float>(line[2]), static_cast<float>(line[3]));
        const cv::Point2f delta = b - a;
        const float length = static_cast<float>(cv::norm(delta));
        if (length == 0) continue;
        const float alignment = std::abs(delta.dot(axis)) / length;
        if (alignment > 0.97f) parallel.push_back({a, b, ((a + b) * 0.5f).dot(normal)});
        else if (alignment < 0.20f) perpendicular.push_back({a, b, ((a + b) * 0.5f).dot(axis)});
    }
    auto groups = groupSegments(parallel, axis, static_cast<float>(image.cols) * 0.025f);
    groups.erase(std::remove_if(groups.begin(), groups.end(), [&](const LineGroup& group) {
        return group.length < image.cols * 0.12f;
    }), groups.end());
    if (groups.size() < 2) {
        std::cerr << "Could not detect the two outer edges.\n";
        return 1;
    }

    cv::Mat result = image.clone();
    const cv::Scalar yellow(0, 255, 255);
    const int thickness = std::max(1, cvRound(image.cols / 300.0));
    auto draw = [&](const LineGroup& group, bool full) {
        cv::Point a = group.a, b = group.b;
        if (full) {
            cv::Point2f direction = group.b - group.a;
            direction *= static_cast<float>(2 * std::max(image.cols, image.rows) / cv::norm(direction));
            a = group.a - direction;
            b = group.b + direction;
            cv::clipLine(image.size(), a, b);
        }
        cv::line(result, a, b, yellow, thickness, cv::LINE_AA);
    };

    if (extended) {
        draw(groups.front(), true);
        draw(groups.back(), true);
    } else {
        for (const auto& group : groups) draw(group, false);
        auto endGroups = groupSegments(perpendicular, normal, static_cast<float>(image.cols) * 0.025f);
        endGroups.erase(std::remove_if(endGroups.begin(), endGroups.end(), [&](const LineGroup& group) {
            return group.length < image.rows * 0.40f;
        }), endGroups.end());
        if (!endGroups.empty()) {
            const auto end = std::max_element(endGroups.begin(), endGroups.end(),
                [&](const LineGroup& a, const LineGroup& b) {
                    return ((a.a + a.b) * 0.5f).dot(axis) < ((b.a + b.b) * 0.5f).dot(axis);
                });
            draw(*end, false);
        }
    }

    const std::string output = extended ? "exercise3_result.png" : "exercise4_result.png";
    if (!cv::imwrite(output, result) || (extended && !cv::imwrite("exercise3_canny.png", edges))) {
        std::cerr << "Cannot save output images.\n";
        return 1;
    }
    std::cout << "Saved: " << output;
    if (extended) std::cout << ", exercise3_canny.png";
    std::cout << '\n';
    if (showWindow) {
        if (extended) cv::imshow("canny", edges);
        cv::imshow("result", result);
        cv::waitKey(0);
    }
    return 0;
}
