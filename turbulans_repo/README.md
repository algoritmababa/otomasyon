# turbulans

Türbülans seviyesi sınıflandırma (OpenCV + C++)

Görüntüdeki türbülansı **düşük / orta / yüksek** olarak sınıflandırır.
Yöntem: elle tasarlanmış 15 özellik + `cv::ml::RTrees` (Random Forest).
Pozlama kalite kontrolü ve z-skor normalizasyonu ile parlaklık / kontrast
farklarına karşı dayanıklıdır.

## Derleme

```bash
sudo apt-get install libopencv-dev cmake g++
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Veri düzeni

```
veri/
  dusuk/   *.jpg|png|bmp|tif
  orta/
  yuksek/
```

## Eğitim

```bash
./build/turb_train veri/ model.yml --folds 5 --trees 300 --depth 12
# pozlaması kötü görüntüleri de eğitime almak için: --pozlama-kontrol-yok
```

Önce 5 katlı (katmanlı) çapraz doğrulama yapar ve karışıklık matrisini,
sınıf bazında kesinlik/duyarlılık/F1 değerlerini ve düşük↔yüksek karışma
sayısını yazdırır. Sonra tüm veriyle son modeli eğitip `model.yml` olarak
kaydeder ve özellik önemlerini listeler. Sınıf dengesizliği, sınıf
frekansının tersiyle (priors) telafi edilir.

## Tahmin

```bash
./build/turb_predict model.yml goruntu.png baska_klasor/
```

Çıktı: `dosya <TAB> sınıf <TAB> güven <TAB> pozlama` (güven = ağaç oylarının oranı).
Pozlaması kötü görüntüde sınıf ve güven `-` olur, son sütunda neden yazar:
`pozlama_kotu:karanlik`, `asiri_parlak`, `siyah_kirpilma`, `beyaz_kirpilma`,
`kontrast_yok`.

## Hazır ölçümlerden (CSV) eğitim ve test

Video pencerelerinden önceden çıkarılmış ölçümler (jitter, flow, sharpness, ...)
için:

```bash
./build/turb_csv olcumler.csv --test-orani 0.3 --seed 42 --model csv_model.yml --loro
# belirli kolonları dışarıda bırakmak için: --haric intensity_mean,intensity_p95
# yalnızca 17:00'dan önceki kayıtlar için:  --saat-oncesi 17:00
```

- CSV'de `recording` ve `category` (LOW / MEDIUM / HIGH) kolonları zorunlu.
  Sayısal kolonlar özellik olur; pencere/kare/ROI kolonları ve tamamı NaN olan
  kolonlar atlanır, kısmen boş olanlar eğitim medyanıyla doldurulur.
- Bölme **kayıt (video) bazında** yapılır; aynı videonun pencereleri hem
  eğitimde hem testte olmaz. Tek kaydı olan sınıfta pencereler zamana göre
  bölünür ve bu durum uyarıyla belirtilir.
- Sonuçlar pencere bazında ve kayıt bazında (çoğunluk oyu) raporlanır.
- `--saat-oncesi HH:MM`: kayıt saati (note içindeki `@tarih saat`, yoksa kayıt
  adı) bu saatten önce olan kayıtlar kullanılır; çıkarılanlar listelenir.
- `--zaman-testi HH:MM`: rastgele bölme yerine bu saatten önceki kayıtlarla
  eğitir, sonrakilerle test eder (ör. akşam görüntülerinin etkisini ölçmek).
- `--loro`: her kaydı sırayla dışarıda bırakan çapraz doğrulama ve hatalı
  kayıtların Cn2 değerleriyle listesi.

## Pozlama dayanıklılığı (`src/exposure.cpp`)

1. **Kalite kontrolü** (`analyzeExposure`): kırpılmış piksel oranı (<5 veya
   >250, eşik %20), ortalama parlaklık (0.08–0.92) ve kontrast (std ≥ 0.01)
   ölçülür. Eşikler `ExposureConfig` içinde. Kötü pozlanmış görüntü
   sınıflandırılmaz, eğitime de alınmaz.
2. **Z-skor normalizasyonu** (`normalizeZScore`): tüm özellikler
   (g − μ) / σ görüntüsünden hesaplanır. Böylece parlaklık kazancı ve ofseti
   özellikleri etkilemez.

## Özellikler (`src/features.cpp`)

| Grup | Özellikler |
|---|---|
| Gradyan (2 ölçek) | Sobel büyüklüğünün ortalaması ve std'si |
| Laplacian | mutlak ortalama, std |
| Spektrum | Hanning pencereli DFT'de düşük / orta / yüksek bant enerji oranı |
| Yerel varyans | 7×7 ve 21×21 pencerede ortalama ve std |
| Yapı tensörü | yönelim tutarlılığı (düzenli akış ↔ kaotik doku) |
| Yoğunluk | z-skor görüntünün [−3, 3] aralığındaki histogram entropisi |

Görüntüler önce gri tonlamaya çevrilir, 256×256 boyutuna getirilir ve
z-skor ile normalize edilir.
