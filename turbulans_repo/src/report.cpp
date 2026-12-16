#include "report.hpp"
#include "features.hpp"

#include <cstdio>

namespace turb {

void printConfusion(const cv::Mat& cm) {
    const int k = cm.rows;
    std::printf("\nKarisiklik matrisi (satir = gercek, sutun = tahmin)\n%10s", "");
    for (int j = 0; j < k; ++j) std::printf("%9s", kClassNames[j].c_str());
    std::printf("\n");
    int correct = 0, total = 0;
    for (int i = 0; i < k; ++i) {
        std::printf("%10s", kClassNames[i].c_str());
        for (int j = 0; j < k; ++j) {
            std::printf("%9d", cm.at<int>(i, j));
            total += cm.at<int>(i, j);
            if (i == j) correct += cm.at<int>(i, j);
        }
        std::printf("\n");
    }
    std::printf("\nSinif bazinda:\n");
    double f1Sum = 0;
    for (int c = 0; c < k; ++c) {
        int tp = cm.at<int>(c, c), rowSum = 0, colSum = 0;
        for (int j = 0; j < k; ++j) { rowSum += cm.at<int>(c, j); colSum += cm.at<int>(j, c); }
        double prec = colSum ? double(tp) / colSum : 0, rec = rowSum ? double(tp) / rowSum : 0;
        double f1 = prec + rec > 0 ? 2 * prec * rec / (prec + rec) : 0;
        f1Sum += f1;
        std::printf("  %-7s kesinlik=%.3f  duyarlilik=%.3f  F1=%.3f\n",
                    kClassNames[c].c_str(), prec, rec, f1);
    }
    // Sıralı sınıflarda en kötü hata: düşük <-> yüksek karışması
    int far = cm.at<int>(0, 2) + cm.at<int>(2, 0);
    std::printf("\nDogruluk: %.3f   Makro-F1: %.3f   dusuk<->yuksek karismasi: %d\n",
                total ? double(correct) / total : 0, f1Sum / k, far);
}

}  // namespace turb
