# Klasik Takip Yöntemleri İçin 6 Temel Metrik

Bu doküman; KCF, CSRT, MOSSE ve MedianFlow gibi klasik tekli nesne takibi yöntemlerini karşılaştırırken kullanılacak 6 metriği sade dille açıklar. Kutu, kare, tracker gibi temel kavramlar ve test videosu seçimi için: [object-tracking-benchmark.md](object-tracking-benchmark.md)

## Özet

| # | Metrik | Yanıtladığı soru | İyi olan |
|---|---|---|---|
| 1 | **Success AUC** (ana metrik) | Kutu genel olarak ne kadar iyi örtüşüyor? | Yüksek |
| 2 | **OP@0.5** | Karelerin yüzde kaçında kutu kabul edilebilir? | Yüksek |
| 3 | **DP@20px** | Karelerin yüzde kaçında merkez doğru yerde? | Yüksek |
| 4 | **Kayıp oranı** | Videoların yüzde kaçında hedef kaybedildi? | Düşük |
| 5 | **FPS (CPU)** | Saniyede ortalama kaç kare işleniyor? | Yüksek |
| 6 | **p95 gecikme** | Yavaş anlarda bir kare ne kadar sürüyor? | Düşük |

İlk üçü **doğruluğu**, dördüncüsü **güvenilirliği**, son ikisi **hızı** ölçer.

## Hesapların dayandığı iki ölçü

Her karede tracker'ın kutusu, insan tarafından doğrulanmış **referans kutuyla** karşılaştırılır:

- **IoU (örtüşme)** = ortak alan / birleşim alanı. Birleşim, iki kutunun birlikte kapladığı alandır; ortak kısım bir kez sayılır. 1 birebir aynı, 0 hiç değmiyor demektir.
- **Merkez hatası** = iki kutunun merkezleri arasındaki piksel mesafesi: `√((x₁ − x₂)² + (y₁ − y₂)²)`

### Örnek veri

Aşağıdaki 10 karelik örnek, ilk üç metriğin hesabında kullanılacak:

| Kare | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| **IoU** | 0,9 | 0,8 | 0,8 | 0,7 | 0,6 | 0,6 | 0,4 | 0,3 | 0,1 | 0,0 |
| **Merkez hatası (px)** | 3 | 5 | 6 | 8 | 12 | 15 | 19 | 28 | 60 | 140 |

## 1. Success AUC

**Ne ölçer?** Kutunun hem yerinin hem boyutunun genel doğruluğunu.

**Nasıl hesaplanır?** "IoU'su şu eşiği geçen karelerin oranı nedir?" sorusu 0'dan 1'e kadar tüm eşikler için sorulur. Çıkan eğrinin altında kalan alan Success AUC'dir. Pratikte **ortalama IoU'ya** çok yakındır.

**Örnek:** IoU toplamı 5,2; 5,2 / 10 = **0,52**

**Dikkat:** Nerede hata yapıldığını söylemez. Hep biraz kayık bir tracker ile yarı yolda hedefi kaybeden tracker aynı notu alabilir. Kayıp oranıyla birlikte okuyun.

## 2. OP@0.5 (Overlap Precision)

**Ne ölçer?** Kutunun "yeterince iyi" olduğu karelerin oranını. Makalelerde SR@0.5 adıyla da geçer.

```text
OP@0.5 = IoU'su 0,5'ten büyük kare sayısı / toplam kare sayısı
```

**Örnek:** İlk 6 kare eşiği geçiyor; 6 / 10 = **%60**

**Dikkat:** 0,51 ile 0,95 aynı sayılır. Kutunun ne kadar sıkı oturduğunu göstermez; bunun için Success AUC'ye bakın.

## 3. DP@20px (Distance Precision)

**Ne ölçer?** Kutunun boyutundan bağımsız olarak merkezin doğru yerde olup olmadığını.

```text
DP@20px = merkez hatası en fazla 20 piksel olan kare sayısı / toplam kare sayısı
```

**Örnek:** İlk 7 kare koşulu sağlıyor; 7 / 10 = **%70**

7. kareye dikkat edin: merkez 19 piksel hatayla kabul edilirken IoU 0,4 ile OP@0.5'te başarısızdır. İki metrik bu yüzden birlikte verilir.

**DP yüksek, OP düşükse** tracker hedefi izliyor ama kutu boyutunu ayarlayamıyor olabilir. Temel KCF ve MOSSE kutu boyutunu değiştirmediği için hedef yaklaşıp uzaklaştığında bu durum sık görülür.

**Dikkat:** 20 piksel, büyük bir hedef için küçük, 15 piksellik bir hedef için çok büyük bir hatadır. Videoların çözünürlükleri veya hedef boyutları çok farklıysa, hatayı hedef boyutuna bölen **Normalized Precision**'ı da ekleyin.

## 4. Kayıp oranı

**Ne ölçer?** Tracker'ın hedefi tamamen kaybetme sıklığını.

```text
Kayıp oranı = hedefin en az bir kez kaybedildiği video sayısı / toplam video sayısı
```

**Örnek:** 20 videonun 3'ünde hedef kaybedildiyse 3 / 20 = **%15**

**Dikkat:** Bu metriğin tek bir standart tanımı yoktur; "kayıp" tanımını siz belirleyip rapora yazmalısınız. Önerilen başlangıç tanımı: **hedef görünürken art arda 10 karede IoU'nun 0,1'in altında kalması.** 10 kare, 30 FPS'te yaklaşık 0,33 saniyedir; videonuzun FPS'ine göre ayarlayın.

Uzun videolarda kayıp olasılığı artar. Tüm yöntemleri aynı videolarda karşılaştırın.

## 5. FPS (CPU)

**Ne ölçer?** Ortalama işleme hızını. Klasik yöntemler genellikle ekran kartı olmadan çalıştığı için CPU'da ölçülür.

```text
FPS = işlenen kare sayısı / toplam işleme süresi (saniye)
```

**Örnek:** 100 karenin 90'ı 10 ms, 10'u 100 ms sürüyor. Toplam 1.900 ms = 1,9 saniye; 100 / 1,9 ≈ **53 FPS**

**Dikkat:** İşlemci modelini mutlaka yazın. Farklı bilgisayarlarda ölçülen FPS değerleri birbiriyle kıyaslanamaz.

## 6. p95 gecikme

**Ne ölçer?** Yavaş anlardaki performansı. Karelerin %95'i bu sürede veya daha kısa sürede işlenir.

**Nasıl hesaplanır?** Kare süreleri küçükten büyüğe sıralanır; %95'lik sıradaki değer alınır.

**Örnek:** Yukarıdaki 100 karede 95. sıradaki değer **100 ms**'dir. 53 FPS akıcı görünür, oysa her on kareden biri canlı 30 FPS görüntüye (kare başına yaklaşık 33 ms) yetişemez.

**Dikkat:** Klasik yöntemlerin çoğunda süre, hedefin veya arama bölgesinin boyutuna göre değişir. Küçük ve büyük hedefli videoları birlikte test edin.

## Ölçüm kuralları

- Tüm yöntemlere aynı videoları ve aynı ilk kutuyu verin.
- İlk kareyi doğruluk hesabına katmayın; o karenin cevabı zaten verilmiştir.
- Hedef görünürken tracker sonuç üretemezse IoU'yu 0, merkez hatasını başarısız sayın.
- Hedefin görünmediği kareleri doğruluk hesabına katmayın.
- İlk 3 metriği önce video içinde hesaplayın, sonra videoların ortalamasını alın.
- FPS ve p95'i aynı çalıştırmada, hedef cihazda ölçün. Video okuma süresinin dahil olup olmadığını yazın.
- Kütüphane sürümünü belirtin. Örneğin OpenCV'deki KCF ile makaledeki KCF aynı sonucu vermeyebilir.

## Rapor tablosu

| Yöntem | Success AUC ↑ | OP@0.5 ↑ | DP@20px ↑ | Kayıp oranı ↓ | FPS (CPU) ↑ | p95 (ms) ↓ |
|---|---|---|---|---|---|---|
| MOSSE | | | | | | |
| KCF | | | | | | |
| CSRT | | | | | | |
| MedianFlow | | | | | | |

Tablonun altına yazın: işlemci, kütüphane sürümü, video sayısı, "kayıp" tanımı.

## Sonuçlar nasıl yorumlanır?

| Görülen durum | Olası anlamı |
|---|---|
| DP yüksek, OP düşük | Yer doğru, kutu boyutu yanlış |
| AUC iyi, kayıp oranı yüksek | Çoğu zaman iyi, ama bazı videolarda hedefi tamamen kaçırıyor |
| OP yüksek, AUC orta | Kutu kabul edilebilir ama hedefe sıkı oturmuyor |
| FPS yüksek, p95 de yüksek | Ortalama hızlı, ara sıra takılıyor |

**Karar sırası:**

1. p95 gecikmesi sınırı aşan yöntemleri eleyin (30 FPS canlı görüntü için yaklaşık 33 ms).
2. Kayıp oranı kabul edilemez olanları eleyin.
3. Kalanları Success AUC'ye göre sıralayın; yakın sonuçlarda OP@0.5 ve DP@20px'e bakın.
