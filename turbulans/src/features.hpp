#pragma once
#include <opencv2/core.hpp>
#include <string>
#include <vector>

namespace turb {

// Sınıf sırası: 0 = düşük, 1 = orta, 2 = yüksek
extern const std::vector<std::string> kClassNames;

// Tek bir görüntüden sabit uzunlukta özellik vektörü çıkarır.
std::vector<float> extractFeatures(const cv::Mat& image);

// Özellik adları (extractFeatures ile aynı sırada).
const std::vector<std::string>& featureNames();

// Bir klasördeki görüntü dosyalarını (jpg, png, bmp, tif) sıralı listeler.
std::vector<std::string> listImages(const std::string& dir);

}  // namespace turb
