// Video pencerelerinden önceden çıkarılmış ölçümlerin (CSV) Random Forest ile
// eğitimi ve testi.
//
// Kullanım:
//   turb_csv <olcumler.csv> [--test-orani 0.3] [--seed 42] [--trees 300]
//            [--depth 8] [--haric kolon1,kolon2] [--model model.yml] [--loro]
//            [--saat-oncesi HH:MM] [--zaman-testi HH:MM]
//
// CSV'de "recording" ve "category" (LOW / MEDIUM / HIGH) kolonları zorunludur.
// Sayısal kolonlar özellik olarak kullanılır; meta kolonlar (pencere, kare ve
// ROI bilgileri) ve tamamı boş (NaN) kolonlar dışarıda bırakılır. Kısmen boş
// kolonlar eğitim kümesinin medyanıyla doldurulur.
//
// Bölme KAYIT bazında yapılır: aynı videonun pencereleri birbirine çok benzediği
// için hepsi ya eğitimde ya testte olur. Tek kaydı olan sınıflarda bu mümkün
// olmadığından o kaydın pencereleri zamana göre bölünür (son pencereler test).
//
// --saat-oncesi 17:00: yalnızca kayıt saati 17:00'dan önce olan kayıtlar
// kullanılır. Saat, "note" kolonundaki "@YYYY-MM-DD HH:MM:SS" bilgisinden,
// yoksa "YY-MM-DD_HH-MM-SS..." biçimindeki kayıt adından okunur.
//
// --zaman-testi 17:00: rastgele bölme yerine, saati 17:00'dan önce olan
// kayıtlarla eğitir, 17:00 ve sonrasındakilerle test eder (ör. akşam
// görüntülerinin modele etkisini ölçmek için).
//
// --loro: ek olarak "bir kaydı dışarıda bırak" çapraz doğrulaması yapar.

#include "report.hpp"

#include <opencv2/ml.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

const std::map<std::string, int> kLabel = {{"LOW", 0}, {"MEDIUM", 1}, {"HIGH", 2}};
const char* kShort[] = {"LOW", "MEDIUM", "HIGH"};

// Özellik olmayan kolonlar
const std::set<std::string> kMeta = {"window", "start_frame", "end_frame", "frames",
                                     "roi_x",  "roi_y",       "roi_w",     "roi_h"};

struct Row {
    std::string recording, note;
    int label = -1, window = 0;
    std::string time;      // "HH:MM" (bilinmiyorsa boş)
    std::vector<float> x;  // NaN olabilir
};

struct Options {
    std::string csv, modelPath;
    double testRatio = 0.3;
    unsigned seed = 42;
    int trees = 300, depth = 8;
    std::set<std::string> exclude;
    bool loro = false;
    std::string beforeTime;  // "HH:MM"; boşsa filtre yok
    std::string splitTime;   // "HH:MM"; doluysa zamana göre bölme
};

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    for (char ch : line) {
        if (ch == '"') quoted = !quoted;
        else if (ch == ',' && !quoted) { out.push_back(cur); cur.clear(); }
        else if (ch != '\r') cur += ch;
    }
    out.push_back(cur);
    return out;
}

bool parseFloat(const std::string& s, float& v) {
    if (s.empty()) return false;
    char* end = nullptr;
    v = std::strtof(s.c_str(), &end);
    return end && *end == '\0';
}

// Notun içindeki "Cn2=..." değerini okur (yalnızca raporlama için).
std::string cn2Of(const std::string& note) {
    auto p = note.find("Cn2=");
    if (p == std::string::npos) return "?";
    auto e = note.find(' ', p);
    return note.substr(p + 4, e == std::string::npos ? std::string::npos : e - p - 4);
}

// Kaydın saatini "HH:MM" olarak döndürür; bulunamazsa boş.
std::string timeOf(const std::string& note, const std::string& recording) {
    auto p = note.find('@');
    if (p != std::string::npos) {
        auto sp = note.find(' ', p);
        if (sp != std::string::npos && sp + 6 <= note.size()) return note.substr(sp + 1, 5);
    }
    // Kayıt adı: YY-MM-DD_HH-MM-SS-...
    auto u = recording.find('_');
    if (u != std::string::npos && u + 6 <= recording.size()) {
        std::string t = recording.substr(u + 1, 5);
        if (t.size() == 5 && t[2] == '-') { t[2] = ':'; return t; }
    }
    return "";
}

cv::Ptr<cv::ml::RTrees> fitForest(const std::vector<Row>& rows, const std::vector<int>& idx,
                                  const std::vector<float>& fill, const Options& o,
                                  int nFeat) {
    cv::Mat X(static_cast<int>(idx.size()), nFeat, CV_32F), y(static_cast<int>(idx.size()), 1, CV_32S);
    int counts[3] = {0, 0, 0};
    for (size_t i = 0; i < idx.size(); ++i) {
        const Row& r = rows[idx[i]];
        for (int j = 0; j < nFeat; ++j)
            X.at<float>(int(i), j) = std::isnan(r.x[j]) ? fill[j] : r.x[j];
        y.at<int>(int(i)) = r.label;
        ++counts[r.label];
    }
    // Sınıf ağırlıkları: frekansın tersi. OpenCV yalnızca eğitimde bulunan
    // sınıflar için (etiket sırasıyla) ağırlık bekler.
    int present = (counts[0] > 0) + (counts[1] > 0) + (counts[2] > 0);
    cv::Mat priors(1, present, CV_32F);
    for (int c = 0, k = 0; c < 3; ++c)
        if (counts[c]) priors.at<float>(k++) = float(idx.size()) / (present * counts[c]);

    auto rf = cv::ml::RTrees::create();
    rf->setMaxDepth(o.depth);
    rf->setMinSampleCount(2);
    rf->setActiveVarCount(0);
    rf->setPriors(priors);
    rf->setCalculateVarImportance(true);
    rf->setTermCriteria({cv::TermCriteria::MAX_ITER, o.trees, 0});
    rf->train(cv::ml::TrainData::create(X, cv::ml::ROW_SAMPLE, y));
    return rf;
}

std::vector<float> medians(const std::vector<Row>& rows, const std::vector<int>& idx, int nFeat) {
    std::vector<float> m(nFeat, 0.0f);
    for (int j = 0; j < nFeat; ++j) {
        std::vector<float> v;
        for (int i : idx)
            if (!std::isnan(rows[i].x[j])) v.push_back(rows[i].x[j]);
        if (!v.empty()) {
            std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
            m[j] = v[v.size() / 2];
        }
    }
    return m;
}

int predictRow(const cv::Ptr<cv::ml::RTrees>& rf, const Row& r, const std::vector<float>& fill) {
    cv::Mat s(1, static_cast<int>(r.x.size()), CV_32F);
    for (size_t j = 0; j < r.x.size(); ++j)
        s.at<float>(0, int(j)) = std::isnan(r.x[j]) ? fill[j] : r.x[j];
    return cvRound(rf->predict(s));
}

}  // namespace

int main(int argc, char** argv) {
    Options o;
    std::vector<std::string> pos;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() { return std::string(i + 1 < argc ? argv[++i] : ""); };
        if (a == "--test-orani") o.testRatio = std::atof(next().c_str());
        else if (a == "--seed") o.seed = static_cast<unsigned>(std::atoi(next().c_str()));
        else if (a == "--trees") o.trees = std::atoi(next().c_str());
        else if (a == "--depth") o.depth = std::atoi(next().c_str());
        else if (a == "--model") o.modelPath = next();
        else if (a == "--loro") o.loro = true;
        else if (a == "--saat-oncesi") o.beforeTime = next();
        else if (a == "--zaman-testi") o.splitTime = next();
        else if (a == "--haric") {
            std::stringstream ss(next());
            for (std::string c; std::getline(ss, c, ',');) o.exclude.insert(c);
        } else pos.push_back(a);
    }
    if (pos.size() != 1) {
        std::cerr << "Kullanim: turb_csv <olcumler.csv> [--test-orani 0.3] [--seed 42] "
                     "[--trees 300] [--depth 8] [--haric k1,k2] [--model model.yml] [--loro] "
                     "[--saat-oncesi HH:MM] [--zaman-testi HH:MM]\n";
        return 1;
    }
    o.csv = pos[0];

    // --- CSV oku ---
    std::ifstream in(o.csv);
    if (!in) { std::cerr << "Acilamadi: " << o.csv << "\n"; return 1; }
    std::string line;
    std::getline(in, line);
    const auto header = splitCsvLine(line);
    auto col = [&](const std::string& n) {
        auto it = std::find(header.begin(), header.end(), n);
        return it == header.end() ? -1 : int(it - header.begin());
    };
    const int cRec = col("recording"), cCat = col("category"), cNote = col("note"),
              cWin = col("window");
    if (cRec < 0 || cCat < 0) { std::cerr << "recording / category kolonu yok\n"; return 1; }

    std::vector<std::vector<std::string>> raw;
    std::set<std::string> droppedRecs;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto r = splitCsvLine(line);
        if (!o.beforeTime.empty()) {
            const std::string t = timeOf(cNote >= 0 ? r[cNote] : "", r[cRec]);
            if (t.empty() || t >= o.beforeTime) { droppedRecs.insert(r[cRec]); continue; }
        }
        raw.push_back(r);
    }
    if (!o.beforeTime.empty()) {
        std::printf("Saat filtresi: %s ve sonrasi (veya saati okunamayan) %zu kayit cikarildi:\n",
                    o.beforeTime.c_str(), droppedRecs.size());
        for (const auto& r : droppedRecs) std::printf("  %s\n", r.c_str());
    }

    // Özellik kolonları: tümü sayısal (veya NaN) olan, meta olmayan, en az bir değeri dolu
    std::vector<int> featCols;
    std::vector<std::string> featNames;
    for (int j = 0; j < int(header.size()); ++j) {
        const auto& n = header[j];
        if (j == cRec || j == cCat || kMeta.count(n) || o.exclude.count(n)) continue;
        bool numeric = true, anyValue = false;
        for (const auto& r : raw) {
            float v;
            if (j >= int(r.size())) { numeric = false; break; }
            if (r[j] == "NaN" || r[j] == "nan") continue;
            if (!parseFloat(r[j], v)) { numeric = false; break; }
            anyValue = true;
        }
        if (numeric && anyValue) { featCols.push_back(j); featNames.push_back(n); }
    }
    const int nFeat = int(featCols.size());

    std::vector<Row> rows;
    for (const auto& r : raw) {
        auto it = kLabel.find(r[cCat]);
        if (it == kLabel.end()) { std::cerr << "Bilinmeyen kategori atlandi: " << r[cCat] << "\n"; continue; }
        Row row;
        row.recording = r[cRec];
        row.note = cNote >= 0 ? r[cNote] : "";
        row.label = it->second;
        row.window = cWin >= 0 ? std::atoi(r[cWin].c_str()) : 0;
        row.time = timeOf(row.note, row.recording);
        for (int j : featCols) {
            float v;
            row.x.push_back(parseFloat(r[j], v) ? v : NAN);
        }
        rows.push_back(row);
    }

    std::printf("Ozellik sayisi: %d\n  ", nFeat);
    for (const auto& n : featNames) std::printf("%s ", n.c_str());
    std::printf("\n");
    if (!o.exclude.empty()) {
        std::printf("Haric tutulan: ");
        for (const auto& n : o.exclude) std::printf("%s ", n.c_str());
        std::printf("\n");
    }

    // --- Kayıt bazında katmanlı bölme ---
    std::map<std::string, std::vector<int>> byRec;
    for (int i = 0; i < int(rows.size()); ++i) byRec[rows[i].recording].push_back(i);
    std::vector<std::string> recsOf[3];
    for (const auto& [rec, idx] : byRec) recsOf[rows[idx[0]].label].push_back(rec);

    std::mt19937 rng(o.seed);
    std::vector<int> trainIdx, testIdx;
    std::set<std::string> testRecs;
    if (!o.splitTime.empty()) {
        // Zamana göre bölme: saat < splitTime eğitim, diğerleri test
        int n[2][3] = {{0, 0, 0}, {0, 0, 0}};
        for (const auto& [rec, idx] : byRec) {
            const Row& r0 = rows[idx[0]];
            const bool isTest = r0.time.empty() || r0.time >= o.splitTime;
            if (isTest) testRecs.insert(rec);
            ++n[isTest][r0.label];
            for (int i : idx) (isTest ? testIdx : trainIdx).push_back(i);
        }
        std::printf("\nBolme (zamana gore, %s oncesi egitim / sonrasi test):\n", o.splitTime.c_str());
        for (int c = 0; c < 3; ++c)
            std::printf("  %-6s: %d kayit egitim, %d kayit test\n", kShort[c], n[0][c], n[1][c]);
    }
    if (o.splitTime.empty()) std::printf("\nBolme (kayit bazinda, test orani %.2f):\n", o.testRatio);
    for (int c = 0; c < 3 && o.splitTime.empty(); ++c) {
        auto recs = recsOf[c];
        std::shuffle(recs.begin(), recs.end(), rng);
        if (recs.size() == 1) {
            // Tek kayıt: pencereleri zamana göre böl, son pencereler teste
            auto idx = byRec[recs[0]];
            std::sort(idx.begin(), idx.end(), [&](int a, int b) { return rows[a].window < rows[b].window; });
            int nTest = std::max(1, int(std::round(idx.size() * o.testRatio)));
            for (int k = 0; k < int(idx.size()); ++k)
                (k >= int(idx.size()) - nTest ? testIdx : trainIdx).push_back(idx[k]);
            std::printf("  %-6s: tek kayit -> %d pencere egitim, %d pencere test "
                        "(UYARI: ayni kayit, iyimser sonuc)\n",
                        kShort[c], int(idx.size()) - nTest, nTest);
            continue;
        }
        int nTest = std::max(1, int(std::round(recs.size() * o.testRatio)));
        int trW = 0, teW = 0;
        for (int k = 0; k < int(recs.size()); ++k) {
            bool isTest = k < nTest;
            if (isTest) testRecs.insert(recs[k]);
            for (int i : byRec[recs[k]]) (isTest ? testIdx : trainIdx).push_back(i);
            (isTest ? teW : trW) += int(byRec[recs[k]].size());
        }
        std::printf("  %-6s: %d kayit egitim (%d pencere), %d kayit test (%d pencere)\n", kShort[c],
                    int(recs.size()) - nTest, trW, nTest, teW);
    }

    // --- Eğit ve test et ---
    const auto fill = medians(rows, trainIdx, nFeat);
    auto rf = fitForest(rows, trainIdx, fill, o, nFeat);

    cv::Mat cm = cv::Mat::zeros(3, 3, CV_32S);
    std::map<std::string, std::vector<int>> votesByRec;
    for (int i : testIdx) {
        int p = predictRow(rf, rows[i], fill);
        ++cm.at<int>(rows[i].label, p);
        votesByRec[rows[i].recording].push_back(p);
    }
    std::printf("\n=== TEST (pencere bazinda, %zu pencere) ===", testIdx.size());
    turb::printConfusion(cm);

    // Kayıt bazında çoğunluk oyu
    cv::Mat cmRec = cv::Mat::zeros(3, 3, CV_32S);
    std::printf("\n=== TEST (kayit bazinda, cogunluk oyu) ===\n");
    std::printf("  %-28s %-10s %-7s %-7s %s\n", "kayit", "Cn2", "gercek", "tahmin", "pencere oylari L/M/H");
    for (const auto& [rec, preds] : votesByRec) {
        int v[3] = {0, 0, 0};
        for (int p : preds) ++v[p];
        int best = int(std::max_element(v, v + 3) - v);
        const Row& r0 = rows[byRec[rec][0]];
        ++cmRec.at<int>(r0.label, best);
        std::printf("  %-28s %-10s %-7s %-7s %d/%d/%d%s\n", rec.c_str(), cn2Of(r0.note).c_str(),
                    kShort[r0.label], kShort[best], v[0], v[1], v[2],
                    best != r0.label ? "   <-- HATA" : "");
    }
    turb::printConfusion(cmRec);

    // Özellik önemleri
    cv::Mat imp = rf->getVarImportance();
    std::vector<int> order(nFeat);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return imp.at<float>(a) > imp.at<float>(b); });
    std::printf("\nOzellik onemleri (ilk 12):\n");
    for (int k = 0; k < std::min(12, nFeat); ++k)
        std::printf("  %-20s %.4f\n", featNames[order[k]].c_str(), imp.at<float>(order[k]));

    if (!o.modelPath.empty()) {
        rf->save(o.modelPath);
        std::printf("\nModel kaydedildi: %s\n", o.modelPath.c_str());
    }

    // --- İsteğe bağlı: bir kaydı dışarıda bırak (LORO) ---
    if (o.loro) {
        cv::Mat cmL = cv::Mat::zeros(3, 3, CV_32S), cmLRec = cv::Mat::zeros(3, 3, CV_32S);
        std::printf("\n=== LORO: hatali kayitlar ===\n");
        for (const auto& [rec, idx] : byRec) {
            std::vector<int> tr;
            for (int i = 0; i < int(rows.size()); ++i)
                if (rows[i].recording != rec) tr.push_back(i);
            const auto f = medians(rows, tr, nFeat);
            auto m = fitForest(rows, tr, f, o, nFeat);
            int v[3] = {0, 0, 0};
            for (int i : idx) {
                int p = predictRow(m, rows[i], f);
                ++cmL.at<int>(rows[i].label, p);
                ++v[p];
            }
            const int best = int(std::max_element(v, v + 3) - v);
            const Row& r0 = rows[idx[0]];
            ++cmLRec.at<int>(r0.label, best);
            if (best != r0.label)
                std::printf("  %-28s Cn2=%-9s gercek=%-6s tahmin=%-6s oylar L/M/H=%d/%d/%d\n",
                            rec.c_str(), cn2Of(r0.note).c_str(), kShort[r0.label], kShort[best],
                            v[0], v[1], v[2]);
        }
        std::printf("\n=== LORO capraz dogrulama (pencere bazinda, %zu kayit) ===", byRec.size());
        turb::printConfusion(cmL);
        std::printf("\n=== LORO capraz dogrulama (kayit bazinda) ===");
        turb::printConfusion(cmLRec);
    }
    return 0;
}
