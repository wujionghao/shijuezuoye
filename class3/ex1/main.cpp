#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {

cv::Mat gammaCorrectionPixelLoop(const cv::Mat& src, double gamma)
{
    CV_Assert(src.depth() == CV_8U);
    cv::Mat dst(src.size(), src.type());
    const int channels = src.channels();

    for (int y = 0; y < src.rows; ++y) {
        const uchar* srcRow = src.ptr<uchar>(y);
        uchar* dstRow = dst.ptr<uchar>(y);
        const int cols = src.cols * channels;
        for (int x = 0; x < cols; ++x) {
            const double normalized = static_cast<double>(srcRow[x]) / 255.0;
            const double corrected = std::pow(normalized, gamma) * 255.0;
            dstRow[x] = cv::saturate_cast<uchar>(std::round(corrected));
        }
    }
    return dst;
}

cv::Mat gammaCorrectionLUT(const cv::Mat& src, double gamma)
{
    CV_Assert(src.depth() == CV_8U);
    cv::Mat lut(1, 256, CV_8UC1);
    uchar* p = lut.ptr<uchar>();
    for (int i = 0; i < 256; ++i) {
        const double normalized = static_cast<double>(i) / 255.0;
        const double corrected = std::pow(normalized, gamma) * 255.0;
        p[i] = cv::saturate_cast<uchar>(std::round(corrected));
    }

    cv::Mat dst;
    cv::LUT(src, lut, dst);
    return dst;
}

cv::Mat makeComparison(const cv::Mat& src, const cv::Mat& loopRes, const cv::Mat& lutRes, double gamma)
{
    auto label = [](cv::Mat img, const std::string& text) {
        cv::Mat out = img.clone();
        if (out.channels() == 1) {
            cv::cvtColor(out, out, cv::COLOR_GRAY2BGR);
        }
        cv::putText(out, text, cv::Point(12, 28), cv::FONT_HERSHEY_SIMPLEX, 0.75,
                    cv::Scalar(0, 255, 255), 2);
        return out;
    };

    std::vector<cv::Mat> panels = {
        label(src, "Original"),
        label(loopRes, "Pixel Loop (gamma=" + cv::format("%.2f", gamma) + ")"),
        label(lutRes, "LUT (gamma=" + cv::format("%.2f", gamma) + ")")
    };
    cv::Mat combined;
    cv::hconcat(panels, combined);
    return combined;
}

}  // namespace

int main(int argc, char* argv[])
{
    bool showWindow = true;
    std::vector<std::string> positional;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--no-window") {
            showWindow = false;
        } else {
            positional.push_back(arg);
        }
    }

    const std::string input = positional.size() >= 1 ? positional[0] : "../face.png";
    const double gamma = positional.size() >= 2 ? std::stod(positional[1]) : 0.45;
    if (gamma <= 0.0) {
        std::cerr << "Gamma must be positive." << std::endl;
        return 1;
    }

    cv::Mat src = cv::imread(input);
    if (src.empty()) {
        std::cerr << "Cannot read image: " << input << std::endl;
        return 1;
    }

    const double t0 = static_cast<double>(cv::getTickCount());
    cv::Mat dstLoop = gammaCorrectionPixelLoop(src, gamma);
    const double t1 = static_cast<double>(cv::getTickCount());
    cv::Mat dstLut = gammaCorrectionLUT(src, gamma);
    const double t2 = static_cast<double>(cv::getTickCount());

    const double freq = cv::getTickFrequency();
    const double loopMs = (t1 - t0) * 1000.0 / freq;
    const double lutMs = (t2 - t1) * 1000.0 / freq;
    const double maxDiff = cv::norm(dstLoop, dstLut, cv::NORM_INF);

    cv::Mat comparison = makeComparison(src, dstLoop, dstLut, gamma);
    if (!cv::imwrite("ex1_pixel_loop.png", dstLoop) ||
        !cv::imwrite("ex1_lut.png", dstLut) ||
        !cv::imwrite("ex1_comparison.png", comparison)) {
        std::cerr << "Cannot write output images in current directory." << std::endl;
        return 1;
    }

    std::cout << "Input: " << input << " (" << src.cols << "x" << src.rows << ")\n"
              << "Gamma: " << gamma << "\n"
              << "Pixel loop time: " << loopMs << " ms\n"
              << "LUT time:        " << lutMs << " ms\n"
              << "Max pixel diff (Loop vs LUT): " << maxDiff << "\n"
              << "Saved: ex1_pixel_loop.png, ex1_lut.png, ex1_comparison.png" << std::endl;

    if (showWindow) {
        cv::imshow("Original", src);
        cv::imshow("Gamma (Pixel Loop)", dstLoop);
        cv::imshow("Gamma (LUT)", dstLut);
        cv::waitKey(0);
        cv::destroyAllWindows();
    }
    return 0;
}
