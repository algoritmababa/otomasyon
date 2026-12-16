#include "exposure.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>

namespace turb {

cv::Mat toGray01(const cv::Mat& image) {
    CV_Assert(!image.empty());
    cv::Mat g;
    if (image.channels() == 3) cv::cvtColor(image, g, cv::COLOR_BGR2GRAY);
    else if (image.channels() == 4) cv::cvtColor(image, g, cv::COLOR_BGRA2GRAY);
    else g = image;

    double scale = 1.0;
    switch (g.depth()) {
        case CV_8U: scale = 1.0 / 255; break;
        case CV_16U: scale = 1.0 / 65535; break;
        default: break;  // kayan noktalı görüntülerin zaten [0, 1] olduğu varsayılır
    }
    cv::Mat out;
    g.convertTo(out, CV_32F, scale);
    return out;
}

ExposureReport analyzeExposure(const cv::Mat& gray01, const ExposureConfig& cfg) {
    CV_Assert(gray01.type() == CV_32F);
    ExposureReport r;
    cv::Scalar m, s;
    cv::meanStdDev(gray01, m, s);
    r.mean = static_cast<float>(m[0]);
    r.stddev = static_cast<float>(s[0]);

    const double n = static_cast<double>(gray01.total());
    r.clipLowRatio = static_cast<float>(cv::countNonZero(gray01 <= cfg.clipLow) / n);
    r.clipHighRatio = static_cast<float>(cv::countNonZero(gray01 >= cfg.clipHigh) / n);

    // En belirgin sorunu neden olarak yaz
    if (r.stddev < cfg.minStd) r.reason = "kontrast_yok";
    else if (r.clipHighRatio > cfg.maxClipRatio) r.reason = "beyaz_kirpilma";
    else if (r.clipLowRatio > cfg.maxClipRatio) r.reason = "siyah_kirpilma";
    else if (r.mean < cfg.minMean) r.reason = "karanlik";
    else if (r.mean > cfg.maxMean) r.reason = "asiri_parlak";
    r.ok = r.reason.empty();
    return r;
}

cv::Mat normalizeZScore(const cv::Mat& gray01) {
    cv::Scalar m, s;
    cv::meanStdDev(gray01, m, s);
    cv::Mat z;
    gray01.convertTo(z, CV_32F, 1.0 / std::max(s[0], 1e-6), -m[0] / std::max(s[0], 1e-6));
    return z;
}

}  // namespace turb
