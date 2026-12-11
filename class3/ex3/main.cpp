#include <opencv2/opencv.hpp>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {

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

cv::Mat enhanceWithCLAHE(const cv::Mat& bgr)
{
    cv::Mat lab;
    cv::cvtColor(bgr, lab, cv::COLOR_BGR2Lab);
    std::vector<cv::Mat> ch;
    cv::split(lab, ch);
    cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.5, cv::Size(8, 8));
    clahe->apply(ch[0], ch[0]);
    cv::merge(ch, lab);
    cv::Mat dst;
    cv::cvtColor(lab, dst, cv::COLOR_Lab2BGR);
    return dst;
}

cv::Mat makeGammaGrid(const cv::Mat& src)
{
    const std::vector<double> gammas = {0.50, 0.30, 0.20, 0.12};
    std::vector<cv::Mat> tiles;
    tiles.reserve(gammas.size());
    for (double g : gammas) {
        cv::Mat res = gammaCorrectionLUT(src, g);
        cv::putText(res, cv::format("gamma=%.2f", g), cv::Point(12, 28),
                    cv::FONT_HERSHEY_SIMPLEX, 0.75, cv::Scalar(0, 255, 255), 2);
        tiles.push_back(res);
    }

    cv::Mat top, bottom, grid;
    cv::hconcat(tiles[0], tiles[1], top);
    cv::hconcat(tiles[2], tiles[3], bottom);
    cv::vconcat(top, bottom, grid);
    return grid;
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

    const std::string input = positional.size() >= 1 ? positional[0] : "../dark_corridor.png";
    const double gamma = positional.size() >= 2 ? std::stod(positional[1]) : 0.20;
    if (gamma <= 0.0) {
        std::cerr << "Gamma must be positive." << std::endl;
        return 1;
    }

    cv::Mat src = cv::imread(input, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cerr << "Cannot read image: " << input << std::endl;
        return 1;
    }

    cv::Mat revealed = gammaCorrectionLUT(src, gamma);
    cv::Mat revealedClahe = enhanceWithCLAHE(revealed);
    cv::Mat grid = makeGammaGrid(src);

    if (!cv::imwrite("ex3_revealed.png", revealed) ||
        !cv::imwrite("ex3_revealed_clahe.png", revealedClahe) ||
        !cv::imwrite("ex3_gamma_grid.png", grid)) {
        std::cerr << "Cannot write output images in current directory." << std::endl;
        return 1;
    }

    std::cout << "Input: " << input << " (" << src.cols << "x" << src.rows << ")\n"
              << "Gamma: " << gamma << "\n"
              << "Saved: ex3_revealed.png, ex3_revealed_clahe.png, ex3_gamma_grid.png" << std::endl;

    if (showWindow) {
        cv::imshow("Original (Underexposed)", src);
        cv::imshow("Gamma Revealed", revealed);
        cv::imshow("Gamma + CLAHE", revealedClahe);
        cv::imshow("Gamma Grid", grid);
        cv::waitKey(0);
        cv::destroyAllWindows();
    }
    return 0;
}
