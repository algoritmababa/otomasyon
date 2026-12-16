# Türbülans seviyesi sınıflandırma (OpenCV + C++)

Görüntüdeki türbülansı **düşük / orta / yüksek** olarak sınıflandırır.
Yöntem: elle tasarlanmış 16 özellik + `cv::ml::RTrees` (Random Forest).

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

Çıktı: `dosya <TAB> sınıf <TAB> güven` (güven = ağaç oylarının oranı).

## Özellikler (`src/features.cpp`)

| Grup | Özellikler |
|---|---|
| Gradyan (2 ölçek) | Sobel büyüklüğünün ortalaması ve std'si |
| Laplacian | mutlak ortalama, std |
| Spektrum | Hanning pencereli DFT'de düşük / orta / yüksek bant enerji oranı |
| Yerel varyans | 7×7 ve 21×21 pencerede ortalama ve std |
| Yapı tensörü | yönelim tutarlılığı (düzenli akış ↔ kaotik doku) |
| Yoğunluk | std, histogram entropisi |

Görüntüler önce gri tonlamaya çevrilir ve 256×256 boyutuna getirilir.
