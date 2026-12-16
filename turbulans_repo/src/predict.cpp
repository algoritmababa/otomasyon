// Kullanım:
//   turb_predict <model.yml> <goruntu veya klasor> [...]
// Çıktı (sekme ile ayrılmış):
//   dosya  sinif  guven  pozlama
// Pozlaması kötü görüntülerde sınıf ve güven "-" olur, pozlama sütunu nedeni
// verir (karanlik, asiri_parlak, siyah_kirpilma, beyaz_kirpilma, kontrast_yok).

#include "exposure.hpp"
#include "features.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/ml.hpp>

#include <cstdio>
#include <filesystem>
#include <iostream>

using namespace turb;

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Kullanim: turb_predict <model.yml> <goruntu|klasor> [...]\n";
        return 1;
    }
    auto rf = cv::ml::RTrees::load(argv[1]);
    if (rf.empty() || !rf->isTrained()) {
        std::cerr << "Model yuklenemedi: " << argv[1] << "\n";
        return 1;
    }

    std::vector<std::string> files;
    for (int i = 2; i < argc; ++i) {
        if (std::filesystem::is_directory(argv[i])) {
            auto v = listImages(argv[i]);
            files.insert(files.end(), v.begin(), v.end());
        } else {
            files.emplace_back(argv[i]);
        }
    }

    for (const auto& path : files) {
        cv::Mat img = cv::imread(path, cv::IMREAD_UNCHANGED);
        if (img.empty()) { std::cerr << "Okunamadi: " << path << "\n"; continue; }
        const auto rep = analyzeExposure(toGray01(img));
        if (!rep.ok) {
            std::printf("%s\t-\t-\tpozlama_kotu:%s\n", path.c_str(), rep.reason.c_str());
            continue;
        }
        auto f = extractFeatures(img);
        cv::Mat sample(1, static_cast<int>(f.size()), CV_32F, f.data());

        // getVotes: ilk satır sınıf etiketleri, ikinci satır oy sayıları
        cv::Mat votes;
        rf->getVotes(sample, votes, 0);
        int best = 0, bestVotes = -1, total = 0;
        for (int j = 0; j < votes.cols; ++j) {
            int v = votes.at<int>(1, j);
            total += v;
            if (v > bestVotes) { bestVotes = v; best = votes.at<int>(0, j); }
        }
        std::printf("%s\t%s\t%.2f\tok\n", path.c_str(), kClassNames.at(best).c_str(),
                    total ? double(bestVotes) / total : 0.0);
    }
    return 0;
}
