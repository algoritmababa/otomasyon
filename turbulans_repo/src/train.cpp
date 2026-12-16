// Kullanım:
//   turb_train <veri_klasoru> <model.yml> [--folds K] [--trees N] [--depth D]
//              [--pozlama-kontrol-yok]
//
// <veri_klasoru> altında her sınıf için bir klasör beklenir:
//   dusuk/  orta/  yuksek/
// Önce K katlı çapraz doğrulama ile başarım raporlanır, sonra tüm veriyle
// son model eğitilip kaydedilir. Pozlaması kötü görüntüler varsayılan olarak
// eğitime alınmaz (--pozlama-kontrol-yok ile hepsi kullanılır).

#include "exposure.hpp"
#include "features.hpp"
#include "report.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/ml.hpp>

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <string>

using namespace turb;

namespace {

struct Options {
    std::string dataDir, modelPath;
    int folds = 5, trees = 300, depth = 12;
    bool exposureCheck = true;
};

cv::Ptr<cv::ml::RTrees> makeForest(const Options& o, const cv::Mat& priors) {
    auto rf = cv::ml::RTrees::create();
    rf->setMaxDepth(o.depth);
    rf->setMinSampleCount(2);
    rf->setActiveVarCount(0);  // 0 = sqrt(özellik sayısı)
    rf->setPriors(priors);     // sınıf dengesizliğini telafi eder
    rf->setCalculateVarImportance(true);
    rf->setTermCriteria({cv::TermCriteria::MAX_ITER, o.trees, 0});
    return rf;
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    std::vector<std::string> pos;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--folds" && i + 1 < argc) o.folds = std::atoi(argv[++i]);
        else if (a == "--trees" && i + 1 < argc) o.trees = std::atoi(argv[++i]);
        else if (a == "--depth" && i + 1 < argc) o.depth = std::atoi(argv[++i]);
        else if (a == "--pozlama-kontrol-yok") o.exposureCheck = false;
        else pos.push_back(a);
    }
    if (pos.size() != 2) {
        std::cerr << "Kullanim: turb_train <veri_klasoru> <model.yml> "
                     "[--folds K] [--trees N] [--depth D] [--pozlama-kontrol-yok]\n"
                     "Veri klasoru alt klasorleri: dusuk/ orta/ yuksek/\n";
        return 1;
    }
    o.dataDir = pos[0];
    o.modelPath = pos[1];

    // --- Veriyi yükle ve özellik çıkar ---
    cv::Mat X, y;
    std::vector<int> classCount(kClassNames.size(), 0);
    int skipped = 0;
    for (int c = 0; c < static_cast<int>(kClassNames.size()); ++c) {
        const auto files = listImages(o.dataDir + "/" + kClassNames[c]);
        for (const auto& path : files) {
            cv::Mat img = cv::imread(path, cv::IMREAD_UNCHANGED);
            if (img.empty()) { std::cerr << "Okunamadi, atlandi: " << path << "\n"; continue; }
            if (o.exposureCheck) {
                const auto rep = analyzeExposure(toGray01(img));
                if (!rep.ok) {
                    std::fprintf(stderr, "Pozlama kotu (%s), atlandi: %s\n",
                                 rep.reason.c_str(), path.c_str());
                    ++skipped;
                    continue;
                }
            }
            auto f = extractFeatures(img);
            X.push_back(cv::Mat(1, static_cast<int>(f.size()), CV_32F, f.data()).clone());
            y.push_back(c);
            ++classCount[c];
        }
        std::printf("%-7s: %d goruntu\n", kClassNames[c].c_str(), classCount[c]);
    }
    if (skipped) std::printf("Pozlamasi kotu oldugu icin atlanan: %d\n", skipped);
    for (int n : classCount) {
        if (n < o.folds) {
            std::cerr << "Her sinifta en az " << o.folds << " goruntu olmali.\n";
            return 1;
        }
    }

    // Sınıf ağırlıkları: frekansın tersi
    cv::Mat priors(1, static_cast<int>(kClassNames.size()), CV_32F);
    for (int c = 0; c < priors.cols; ++c)
        priors.at<float>(c) = static_cast<float>(X.rows) / (priors.cols * classCount[c]);

    // --- Katmanlı (stratified) K katlı çapraz doğrulama ---
    std::vector<int> fold(X.rows);
    std::mt19937 rng(42);
    for (int c = 0; c < priors.cols; ++c) {
        std::vector<int> idx;
        for (int i = 0; i < y.rows; ++i) if (y.at<int>(i) == c) idx.push_back(i);
        std::shuffle(idx.begin(), idx.end(), rng);
        for (size_t k = 0; k < idx.size(); ++k) fold[idx[k]] = static_cast<int>(k % o.folds);
    }

    cv::Mat cm = cv::Mat::zeros(priors.cols, priors.cols, CV_32S);
    for (int k = 0; k < o.folds; ++k) {
        cv::Mat Xtr, ytr, Xte, yte;
        for (int i = 0; i < X.rows; ++i) {
            if (fold[i] == k) { Xte.push_back(X.row(i)); yte.push_back(y.at<int>(i)); }
            else { Xtr.push_back(X.row(i)); ytr.push_back(y.at<int>(i)); }
        }
        auto rf = makeForest(o, priors);
        rf->train(cv::ml::TrainData::create(Xtr, cv::ml::ROW_SAMPLE, ytr));
        cv::Mat pred;
        rf->predict(Xte, pred);
        for (int i = 0; i < Xte.rows; ++i)
            ++cm.at<int>(yte.at<int>(i), cvRound(pred.at<float>(i)));
        std::printf("Kat %d/%d tamam\n", k + 1, o.folds);
    }
    printConfusion(cm);

    // --- Tüm veriyle son model ---
    auto rf = makeForest(o, priors);
    rf->train(cv::ml::TrainData::create(X, cv::ml::ROW_SAMPLE, y));
    rf->save(o.modelPath);
    std::printf("\nModel kaydedildi: %s\n", o.modelPath.c_str());

    cv::Mat imp = rf->getVarImportance();
    std::vector<int> order(imp.total());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return imp.at<float>(a) > imp.at<float>(b); });
    std::printf("\nOzellik onemleri:\n");
    for (int i : order)
        std::printf("  %-18s %.4f\n", featureNames()[i].c_str(), imp.at<float>(i));
    return 0;
}
