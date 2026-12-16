#include "features.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace fs = std::filesystem;

namespace turb {

const std::vector<std::string> kClassNames = {"dusuk", "orta", "yuksek"};

namespace {

constexpr int kSize = 256;  // Tüm görüntüler bu boyuta getirilir.

void addMeanStd(const cv::Mat& m, std::vector<float>& out) {
    cv::Scalar mean, stddev;
    cv::meanStdDev(m, mean, stddev);
    out.push_back(static_cast<float>(mean[0]));
    out.push_back(static_cast<float>(stddev[0]));
}

// Ortalaması çıkarılmış görüntünün güç spektrumunda, normalize yarıçapa göre
// üç bant (düşük / orta / yüksek) enerji oranı.
void addSpectralBands(const cv::Mat& g, std::vector<float>& out) {
    cv::Mat z = g - cv::mean(g)[0];
    // Kenar etkisini azaltmak için Hanning penceresi
    cv::Mat win;
    cv::createHanningWindow(win, z.size(), CV_32F);
    z = z.mul(win);

    cv::Mat planes[] = {z, cv::Mat::zeros(z.size(), CV_32F)};
    cv::Mat cplx;
    cv::merge(planes, 2, cplx);
    cv::dft(cplx, cplx);
    cv::split(cplx, planes);
    cv::Mat power;
    cv::magnitude(planes[0], planes[1], power);
    power = power.mul(power);

    double band[3] = {0, 0, 0};
    const int h = power.rows, w = power.cols;
    for (int y = 0; y < h; ++y) {
        const float* p = power.ptr<float>(y);
        const double fy = std::min(y, h - y) / (h / 2.0);
        for (int x = 0; x < w; ++x) {
            const double fx = std::min(x, w - x) / (w / 2.0);
            const double r = std::sqrt(fx * fx + fy * fy);  // 0..~1.41
            if (r < 0.1) band[0] += p[x];
            else if (r < 0.4) band[1] += p[x];
            else band[2] += p[x];
        }
    }
    const double total = band[0] + band[1] + band[2] + 1e-12;
    for (double b : band) out.push_back(static_cast<float>(b / total));
}

// Yerel varyans haritası (pencere boyutu k).
cv::Mat localVariance(const cv::Mat& g, int k) {
    cv::Mat mu, mu2;
    cv::blur(g, mu, {k, k});
    cv::blur(g.mul(g), mu2, {k, k});
    cv::Mat v = mu2 - mu.mul(mu);
    cv::max(v, 0.0, v);
    return v;
}

// Gri seviye histogram entropisi (64 kutu).
float histEntropy(const cv::Mat& g) {
    cv::Mat u8;
    g.convertTo(u8, CV_8U, 255.0);
    int histSize = 64;
    float range[] = {0, 256};
    const float* ranges[] = {range};
    cv::Mat hist;
    cv::calcHist(&u8, 1, nullptr, cv::Mat(), hist, 1, &histSize, ranges);
    hist /= static_cast<double>(u8.total());
    double e = 0;
    for (int i = 0; i < histSize; ++i) {
        const float p = hist.at<float>(i);
        if (p > 0) e -= p * std::log2(p);
    }
    return static_cast<float>(e);
}

}  // namespace

const std::vector<std::string>& featureNames() {
    static const std::vector<std::string> names = {
        "grad_mean",       "grad_std",
        "grad_mean_s2",    "grad_std_s2",
        "lap_absmean",     "lap_std",
        "spec_low",        "spec_mid",        "spec_high",
        "lvar7_mean",      "lvar7_std",
        "lvar21_mean",     "lvar21_std",
        "orient_coherence",
        "intensity_std",   "hist_entropy",
    };
    return names;
}

std::vector<float> extractFeatures(const cv::Mat& image) {
    CV_Assert(!image.empty());
    cv::Mat g;
    if (image.channels() == 3) cv::cvtColor(image, g, cv::COLOR_BGR2GRAY);
    else if (image.channels() == 4) cv::cvtColor(image, g, cv::COLOR_BGRA2GRAY);
    else g = image;
    const double scale = g.depth() == CV_16U ? 1.0 / 65535 : 1.0 / 255;
    g.convertTo(g, CV_32F, scale);
    cv::resize(g, g, {kSize, kSize}, 0, 0, cv::INTER_AREA);

    std::vector<float> f;
    f.reserve(featureNames().size());

    // 1) Gradyan büyüklüğü, iki ölçekte
    cv::Mat gx, gy, mag;
    cv::Sobel(g, gx, CV_32F, 1, 0, 3);
    cv::Sobel(g, gy, CV_32F, 0, 1, 3);
    cv::magnitude(gx, gy, mag);
    addMeanStd(mag, f);

    cv::Mat g2, gx2, gy2, mag2;
    cv::pyrDown(g, g2);
    cv::Sobel(g2, gx2, CV_32F, 1, 0, 3);
    cv::Sobel(g2, gy2, CV_32F, 0, 1, 3);
    cv::magnitude(gx2, gy2, mag2);
    addMeanStd(mag2, f);

    // 2) Laplacian
    cv::Mat lap;
    cv::Laplacian(g, lap, CV_32F, 3);
    f.push_back(static_cast<float>(cv::mean(cv::abs(lap))[0]));
    cv::Scalar lm, ls;
    cv::meanStdDev(lap, lm, ls);
    f.push_back(static_cast<float>(ls[0]));

    // 3) Spektral bant oranları
    addSpectralBands(g, f);

    // 4) Yerel varyans, iki pencere boyutunda
    addMeanStd(localVariance(g, 7), f);
    addMeanStd(localVariance(g, 21), f);

    // 5) Yönelim tutarlılığı (yapı tensörü): düzenli akışta yüksek,
    //    türbülanslı / kaotik dokuda düşük.
    cv::Mat jxx, jyy, jxy;
    cv::GaussianBlur(gx.mul(gx), jxx, {0, 0}, 4);
    cv::GaussianBlur(gy.mul(gy), jyy, {0, 0}, 4);
    cv::GaussianBlur(gx.mul(gy), jxy, {0, 0}, 4);
    cv::Mat diff = jxx - jyy, tr = jxx + jyy, root;
    cv::sqrt(diff.mul(diff) + 4 * jxy.mul(jxy), root);
    cv::Mat coh = root / (tr + 1e-6f);
    f.push_back(static_cast<float>(cv::mean(coh)[0]));

    // 6) Genel parlaklık istatistikleri
    cv::Scalar im, is;
    cv::meanStdDev(g, im, is);
    f.push_back(static_cast<float>(is[0]));
    f.push_back(histEntropy(g));

    CV_Assert(f.size() == featureNames().size());
    return f;
}

std::vector<std::string> listImages(const std::string& dir) {
    static const std::vector<std::string> exts = {".jpg", ".jpeg", ".png", ".bmp",
                                                  ".tif", ".tiff"};
    std::vector<std::string> files;
    if (!fs::is_directory(dir)) return files;
    for (const auto& e : fs::directory_iterator(dir)) {
        if (!e.is_regular_file()) continue;
        std::string ext = e.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (std::find(exts.begin(), exts.end(), ext) != exts.end())
            files.push_back(e.path().string());
    }
    std::sort(files.begin(), files.end());
    return files;
}

}  // namespace turb
