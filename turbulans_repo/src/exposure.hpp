#pragma once
#include <opencv2/core.hpp>
#include <string>

namespace turb {

// Pozlama kalite kontrolü eşikleri. Değerler [0, 1] aralığındaki gri seviyeye göre.
struct ExposureConfig {
    float clipLow = 5.0f / 255;     // bunun altı "siyaha kırpılmış" sayılır
    float clipHigh = 250.0f / 255;  // bunun üstü "beyaza kırpılmış" sayılır
    float maxClipRatio = 0.20f;     // kırpılmış piksel oranı üst sınırı
    float minMean = 0.08f;          // ortalama parlaklık alt sınırı
    float maxMean = 0.92f;          // ortalama parlaklık üst sınırı
    float minStd = 0.01f;           // neredeyse düz görüntü (kontrast yok) sınırı
};

struct ExposureReport {
    float mean = 0, stddev = 0;
    float clipLowRatio = 0, clipHighRatio = 0;
    bool ok = true;
    std::string reason;  // ok == false ise nedeni: "karanlik", "asiri_parlak", ...
};

// Görüntüyü tek kanallı, [0, 1] aralığında CV_32F griye çevirir (boyut değişmez).
cv::Mat toGray01(const cv::Mat& image);

// Gri [0, 1] görüntünün pozlamasını ölçer ve eşiklere göre değerlendirir.
ExposureReport analyzeExposure(const cv::Mat& gray01, const ExposureConfig& cfg = {});

// (g - ortalama) / std. Parlaklık kazancı ve ofsetinden bağımsız hale getirir.
cv::Mat normalizeZScore(const cv::Mat& gray01);

}  // namespace turb
