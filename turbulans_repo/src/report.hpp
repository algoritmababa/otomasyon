#pragma once
#include <opencv2/core.hpp>

namespace turb {

// Karışıklık matrisini (CV_32S, satır = gerçek, sütun = tahmin), sınıf bazında
// kesinlik / duyarlılık / F1'i, doğruluğu ve düşük<->yüksek karışmasını yazdırır.
void printConfusion(const cv::Mat& cm);

}  // namespace turb
