#include <opencv2/opencv.hpp>
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

namespace {

cv::Mat equalizeBGR(const cv::Mat& src)
{
    CV_Assert(src.type() == CV_8UC3);
    std::vector<cv::Mat> channels;
    cv::split(src, channels);
    for (cv::Mat& ch : channels) {
        cv::equalizeHist(ch, ch);
    }
    cv::Mat dst;
    cv::merge(channels, dst);
    return dst;
}

cv::Mat equalizeHSV(const cv::Mat& src)
{
    CV_Assert(src.type() == CV_8UC3);
    cv::Mat hsv;
    cv::cvtColor(src, hsv, cv::COLOR_BGR2HSV);
    std::vector<cv::Mat> channels;
    cv::split(hsv, channels);
    cv::equalizeHist(channels[2], channels[2]);
    cv::merge(channels, hsv);
    cv::Mat dst;
    cv::cvtColor(hsv, dst, cv::COLOR_HSV2BGR);
    return dst;
}

cv::Mat drawValueHistogram(const cv::Mat& src, const cv::Mat& bgrEq, const cv::Mat& hsvEq)
{
    auto computeVHist = [](const cv::Mat& bgr) {
        cv::Mat hsv;
        cv::cvtColor(bgr, hsv, cv::COLOR_BGR2HSV);
        std::vector<cv::Mat> ch;
        cv::split(hsv, ch);
        int histSize = 256;
        float range[] = {0.0f, 256.0f};
        const float* histRange = {range};
        cv::Mat hist;
        cv::calcHist(&ch[2], 1, nullptr, cv::Mat(), hist, 1, &histSize, &histRange);
        cv::normalize(hist, hist, 0, 200, cv::NORM_MINMAX);
        return hist;
    };

    cv::Mat hOrig = computeVHist(src);
    cv::Mat hBgr = computeVHist(bgrEq);
    cv::Mat hHsv = computeVHist(hsvEq);

    const int width = 512;
    const int height = 240;
    cv::Mat canvas(height, width, CV_8UC3, cv::Scalar(24, 24, 24));
    const int binW = width / 256;

    for (int i = 1; i < 256; ++i) {
        cv::line(canvas,
                 cv::Point(binW * (i - 1), height - 15 - cvRound(hOrig.at<float>(i - 1))),
                 cv::Point(binW * i, height - 15 - cvRound(hOrig.at<float>(i))),
                 cv::Scalar(180, 180, 180), 1);
        cv::line(canvas,
                 cv::Point(binW * (i - 1), height - 15 - cvRound(hBgr.at<float>(i - 1))),
                 cv::Point(binW * i, height - 15 - cvRound(hBgr.at<float>(i))),
                 cv::Scalar(80, 180, 255), 1);
        cv::line(canvas,
                 cv::Point(binW * (i - 1), height - 15 - cvRound(hHsv.at<float>(i - 1))),
                 cv::Point(binW * i, height - 15 - cvRound(hHsv.at<float>(i))),
                 cv::Scalar(80, 255, 120), 2);
    }

    cv::putText(canvas, "V-Channel Histogram: Gray=Orig, Orange=BGR-Eq, Green=HSV-Eq",
                cv::Point(10, 20), cv::FONT_HERSHEY_SIMPLEX, 0.45, cv::Scalar(230, 230, 230), 1);
    return canvas;
}

cv::Mat makeComparison(const cv::Mat& src, const cv::Mat& bgrEq, const cv::Mat& hsvEq)
{
    auto label = [](cv::Mat img, const std::string& text) {
        cv::Mat out = img.clone();
        cv::putText(out, text, cv::Point(12, 28), cv::FONT_HERSHEY_SIMPLEX, 0.75,
                    cv::Scalar(0, 255, 255), 2);
        return out;
    };

    std::vector<cv::Mat> panels = {
        label(src, "Original"),
        label(bgrEq, "BGR Split Equalize"),
        label(hsvEq, "HSV V-Channel Equalize")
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
    cv::Mat src = cv::imread(input, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cerr << "Cannot read image: " << input << std::endl;
        return 1;
    }

    cv::Mat bgrEq = equalizeBGR(src);
    cv::Mat hsvEq = equalizeHSV(src);
    cv::Mat histImg = drawValueHistogram(src, bgrEq, hsvEq);
    cv::Mat comparison = makeComparison(src, bgrEq, hsvEq);

    if (!cv::imwrite("ex2_bgr_equalized.png", bgrEq) ||
        !cv::imwrite("ex2_hsv_equalized.png", hsvEq) ||
        !cv::imwrite("ex2_hsv_hist.png", histImg) ||
        !cv::imwrite("ex2_comparison.png", comparison)) {
        std::cerr << "Cannot write output images in current directory." << std::endl;
        return 1;
    }

    std::cout << "Input: " << input << " (" << src.cols << "x" << src.rows << ")\n"
              << "Saved: ex2_bgr_equalized.png, ex2_hsv_equalized.png, "
                 "ex2_hsv_hist.png, ex2_comparison.png"
              << std::endl;

    if (showWindow) {
        cv::imshow("Original", src);
        cv::imshow("BGR Split Equalize", bgrEq);
        cv::imshow("HSV V-Channel Equalize", hsvEq);
        cv::imshow("V-Channel Histogram", histImg);
        cv::waitKey(0);
        cv::destroyAllWindows();
    }
    return 0;
}
