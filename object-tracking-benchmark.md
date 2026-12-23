# Object Tracking Benchmark Kriterleri

Bu doküman, nesne takibi (object tracking) performansını ölçecek bir benchmark tasarlanırken dikkat edilmesi gereken kriterleri özetler. Ağırlık çoklu nesne takibindedir (MOT); tekli nesne takibi (SOT) için farklar ayrıca belirtilmiştir.

## Özet: en kritik 6 kural

1. **Tek metriğe güvenmeyin.** HOTA + IDF1 + MOTA'yı ve hız ölçümünü birlikte raporlayın.
2. **Dedektör ile tracker'ı ayırın.** Tracker'ları karşılaştırırken hepsine aynı tespitleri (detection) verin.
3. **Uçtan uca gecikmeyi ölçün.** Yalnızca ortalama FPS değil, p95/p99 gecikmeyi de raporlayın.
4. **Veriyi video/sahne bazında bölün.** Aynı videonun kareleri hem eğitimde hem testte olmamalı.
5. **Sonuçları senaryoya göre kırın.** Ortalama skor, örtüşme veya düşük ışıktaki çöküşü gizler.
6. **Parametreleri test setinde ayarlamayın.** Ayar yalnızca doğrulama (validation) setinde yapılır.

## 1. Kapsamı tanımlayın

Metrik ve veri seçimi bu soruların cevabına bağlıdır:

| Soru | Neden önemli |
|---|---|
| Tek nesne mi, çok nesne mi? | SOT ve MOT farklı metrikler ve protokoller kullanır |
| Online mı, offline mı? | Offline yöntemler gelecekteki kareleri görür; online yöntemlerle aynı tabloda yarıştırılmamalı |
| Kamera sabit mi, hareketli mi? | Hareketli kamerada kamera hareketi telafisi (CMC) belirleyici olabilir |
| Tek kamera mı, çoklu kamera mı? | Çoklu kamerada kameralar arası kimlik eşleme de ölçülmeli |
| Çıktı kutu mu, maske mi, 3B mi? | Benzerlik ölçütü değişir (kutu IoU, maske IoU, 3B IoU veya merkez mesafesi) |
| Hangi hata daha pahalı? | Sayımda kimlik değişimi, güvenlikte kaçırma, kontrol sistemlerinde gecikme öne çıkar |

## 2. Doğruluk metrikleri

### 2.1 Çoklu nesne takibi (MOT)

| Metrik | Ne ölçer | Dikkat edilecek nokta |
|---|---|---|
| **HOTA** | Tespit ve ilişkilendirmeyi dengeli ölçer | Ana metrik olarak önerilir; DetA ve AssA ile birlikte verin |
| **DetA / AssA** | Tespit / ilişkilendirme kalitesi | Sorunun dedektörde mi, tracker'da mı olduğunu gösterir |
| **IDF1** | Kimliğin video boyunca korunması | Uzun süreli takipte önemlidir |
| **MOTA** | FP, FN ve kimlik değişimlerinin toplamı | Tespit kalitesi baskındır; negatif olabilir |
| **IDSW** | Kimlik değişimi sayısı | Ham sayı yanıltıcıdır: az nesne bulan tracker az IDSW üretir. Recall ile birlikte okuyun |
| **Frag** | İzin kesilip yeniden başlaması | Kesintisiz iz gereken uygulamalarda önemlidir |
| **MT / ML** | Ömrünün ≥%80'i / ≤%20'si takip edilen nesneler | Kimliğin korunup korunmadığını göstermez |
| **FP / FN** | Yanlış alarm / kaçırma | Hata maliyeti asimetrikse ayrı raporlayın |

Temel formüller:

```text
MOTA   = 1 - (FN + FP + IDSW) / GT
IDF1   = 2·IDTP / (2·IDTP + IDFP + IDFN)
HOTA_α = sqrt(DetA_α · AssA_α)
HOTA   = HOTA_α değerlerinin ortalaması (α = 0.05, 0.10, ..., 0.95)
```

### 2.2 Tekli nesne takibi (SOT)

- **Success (AUC):** IoU eşikleri boyunca başarı oranının eğri altı alanı.
- **Precision / Normalized Precision:** Tahmin ve gerçek merkez arasındaki mesafe. Normalize sürüm, nesne boyutu ve çözünürlük farklarını azaltır.
- **AO, SR@0.5, SR@0.75:** Ortalama örtüşme ve eşik bazlı başarı oranı.
- **Robustness:** Hedefin ne sıklıkla kaybedildiği.
- **Yeniden yakalama:** Hedef kadrajdan çıkıp döndüğünde bulunabiliyor mu, kaç karede?
- **Protokol:** Tek başlatma (one-pass) ile kayıptan sonra yeniden başlatma sonuçları birbiriyle karşılaştırılamaz.

### 2.3 Uygulamaya özel metrikler

Standart metrikler iş hedefini doğrudan ölçmeyebilir. Gerekirse şunları ekleyin:

- Sayım hatası (çizgi geçişi, bölgedeki nesne sayısı)
- Konum/hız tahmin hatası (piksel veya metre, RMSE)
- Titreme (jitter): sabit nesnede kutunun kareler arası oynaması
- İlk tespitten izin onaylanmasına kadar geçen süre
- Örtüşme sonrası aynı kimlikle geri dönme oranı

## 3. Hız ve kaynak kullanımı

| Ölçüm | Nasıl raporlanmalı |
|---|---|
| **Gecikme** | Kare başına ortalama, p50, p95, p99 (ms) |
| **İşleme hızı (FPS)** | Batch boyutuyla birlikte. Batch > 1 FPS'i artırır ama gerçek zamanlı gecikmeyi temsil etmez |
| **Aşama kırılımı** | Decode, ön işleme, tespit, ReID, ilişkilendirme, son işleme |
| **Bellek** | Tepe RAM ve VRAM; uzun çalışmada artış (sızıntı) |
| **CPU/GPU kullanımı, güç** | Özellikle uç (edge) cihazlarda |
| **Ölçeklenme** | Nesne sayısına göre gecikme (ör. 10, 50, 100, 200 nesne) |

Ölçüm kuralları:

- Isınma (warm-up) karelerini ölçüme katmayın.
- GPU'da asenkron çalışma nedeniyle zamanlayıcıyı okumadan önce senkronize edin (ör. `torch.cuda.synchronize()`).
- "Yalnızca tracker" ve "uçtan uca" süreleri ayrı verin. Yalnızca tracker FPS'i, sistem hızı gibi sunulmamalı.
- Ölçümü hedef donanımda yapın; uç cihazda ısınma kaynaklı yavaşlamayı görmek için yeterince uzun çalıştırın.
- Gerçek zamanlı sistemde işlem yetişmediğinde **kare atlamayı simüle edin**. Tüm kareleri bekleyerek işleyen test, yavaş yöntemleri olduğundan iyi gösterir.

## 4. Veri seti

### 4.1 Kapsanması gereken senaryolar

Her videoyu aşağıdaki özelliklerle etiketleyin ki sonuçlar kırılabilsin:

- Kısmi ve tam örtüşme (süreleriyle birlikte)
- Kalabalık / yüksek nesne yoğunluğu
- Birbirine benzeyen nesneler
- Hızlı veya doğrusal olmayan hareket, hareket bulanıklığı
- Küçük nesneler, ölçek ve görünüm değişimi
- Kadrajdan çıkıp geri girme
- Işık değişimi, gece, yağmur, sis
- Kamera hareketi ve titreşimi
- Düşük FPS, sıkıştırma bozulması, eksik kare
- **Hiç nesne olmayan sahneler** (yanlış alarmı ölçmek için)

### 4.2 Veri bölme ve temsil

- Bölmeyi video, tercihen sahne/kamera bazında yapın; ardışık kareler neredeyse aynıdır ve veri sızıntısı yaratır.
- Kullanılan dedektör ve ReID modellerinin eğitim verisinde test videolarının bulunmadığını kontrol edin.
- Toplam kare sayısı yerine **farklı video ve iz (track) sayısına** önem verin.
- Test verisi üretim ortamını (kamera açısı, çözünürlük, FPS, nesne sınıfları) temsil etmeli.

### 4.3 Etiket kalitesi

- Kimlikler örtüşme sonrasında da tutarlı olmalı; en sık yapılan etiketleme hatalarından biri budur.
- Şunlar için yazılı kural koyun: örtüşen nesnenin kutusu (görünen kısım mı, tamamı mı), kadraj kenarı, minimum nesne boyutu, geri dönen nesnenin kimliği.
- Belirsiz bölgeleri "ignore" olarak işaretleyin; buralardaki tahminler FP sayılmamalı.
- Verinin bir kısmını iki kişiye etiketletip uyumu ölçün. Bu, erişilebilecek skorun pratik tavanını da gösterir.

### 4.4 Hazır veri setleri

| Veri seti | Tür | Öne çıkan yönü |
|---|---|---|
| MOT17 / MOT20 | MOT | Yaya takibi / çok kalabalık sahneler |
| DanceTrack | MOT | Benzer görünüm, karmaşık hareket |
| SportsMOT | MOT | Hızlı hareket eden sporcular |
| KITTI, BDD100K | MOT | Sürüş sahneleri |
| VisDrone | MOT / SOT | Drone görüntüsü, küçük nesneler |
| LaSOT | SOT | Uzun videolar |
| GOT-10k | SOT | Eğitim ve testte ayrık nesne sınıfları |

Bunlar literatürle karşılaştırma için faydalıdır, ancak kendi ortamınızdan toplanmış bir test setinin yerini tutmaz. Kullanmadan önce lisansları, özellikle ticari kullanım koşullarını kontrol edin.

## 5. Adil karşılaştırma

- **Dedektör:** İki ayrı deney yapın: (a) tüm tracker'lar için ortak, diske kaydedilmiş tespitler; (b) uçtan uca sistem. İsteğe bağlı olarak gerçek etiket kutularını girdi verin; bu, ilişkilendirmeyi tespit hatasından büyük ölçüde yalıtır.
- **Girdi:** Aynı çözünürlük, FPS ve ön işleme.
- **Ayar bütçesi:** Her yönteme benzer parametre arama hakkı tanıyın. Kendi yönteminizi ayarlayıp rakibi varsayılan değerlerle çalıştırmak adil değildir.
- **Ek veri:** Harici eğitim verisi kullanan yöntemleri açıkça işaretleyin.
- **Son işleme:** İz enterpolasyonu gelecekteki kareleri kullanır; online sonuçlarda kapatın veya ayrı raporlayın.
- **Baseline:** Basit bir referans ekleyin (ör. SORT veya ByteTrack). Karmaşık yöntemin gerçekten değer katıp katmadığını gösterir.

## 6. Değerlendirme protokolü

Önceden sabitleyip yazılı hale getirin:

- IoU eşiği (MOTA/IDF1 için yaygın değer 0.5) ve eşleştirme yöntemi
- Güven (confidence) eşiği ve nasıl seçildiği
- Sınıf yönetimi: sınıf bazında mı, sınıftan bağımsız mı; ortalama nasıl alınıyor
- Ignore bölgeleri ve minimum nesne boyutu
- Videoların birleştirilmesi: video ortalaması ile tüm veri üzerinden toplam hesap farklı sonuç verir

Metrikleri sıfırdan yazmak yerine [TrackEval](https://github.com/JonathonLuiten/TrackEval) gibi yerleşik bir araç kullanın; küçük uygulama farkları skorları değiştirir.

## 7. İstatistiksel güvenilirlik

- Bağımsız örnek birimi kare değil **videodur**. Güven aralığını videolar üzerinden bootstrap ile hesaplayın.
- İki yöntemi aynı videolarda eşleştirilmiş olarak karşılaştırın; güven aralığı sıfırı içeren farkı "iyileşme" diye sunmayın.
- Rastgelelik içeren (ör. eğitilen) bileşenlerde birden fazla seed ile ortalama ± standart sapma verin.
- Hız ölçümlerini tekrarlayın ve değişkenliği raporlayın.
- Ortalamanın yanında en kötü videoları da listeleyin.

## 8. Dayanıklılık testleri

Temiz veriye kontrollü bozulma ekleyip skorun ne kadar düştüğünü ölçün:

- FPS düşürme (ör. 30 → 15 → 5) ve rastgele kare kaybı
- Çözünürlük düşürme, gürültü, bulanıklık, sıkıştırma
- Tespitleri rastgele silme, kutuları kaydırma, sahte tespit ekleme
- Uzun süreli çalışma: bellek artışı, kimlik sayısının büyümesi, gecikmenin zamanla değişimi

## 9. Tekrarlanabilirlik

Her sonuçla birlikte kaydedin:

- Kod commit'i, model ağırlıklarının sürümü/hash'i, yapılandırma dosyası
- Veri seti sürümü ve bölme listesi
- Donanım, sürücü, kütüphane sürümleri, hassasiyet (FP32/FP16/INT8)
- Seed değerleri
- **Ham tracker çıktıları:** metrik değişirse yeniden çalıştırmadan hesaplama yapılabilir

## 10. Örnek rapor şablonu

**Genel sonuç** (ortak tespitler, online)

| Yöntem | HOTA ↑ | DetA ↑ | AssA ↑ | IDF1 ↑ | MOTA ↑ | IDSW ↓ | Uçtan uca p95 (ms) ↓ | Tepe VRAM ↓ |
|---|---|---|---|---|---|---|---|---|
| Baseline | | | | | | | | |
| Aday A | | | | | | | | |

**Senaryo kırılımı** (HOTA)

| Yöntem | Örtüşme | Kalabalık | Küçük nesne | Düşük ışık | Kamera hareketi |
|---|---|---|---|---|---|
| Baseline | | | | | |
| Aday A | | | | | |

Karar verirken tek bir ağırlıklı skor yerine önce **zorunlu eşikleri** uygulayın (ör. hedef donanımda p95 gecikme kare süresinin altında: 30 FPS için yaklaşık 33 ms), kalan adayları ana metriğe göre sıralayın.

## 11. Kontrol listesi

- [ ] Görev türü, online/offline ayrımı ve hedef donanım tanımlı
- [ ] Ana metrik ve kabul eşikleri deneylerden **önce** belirlendi
- [ ] Bölme video/sahne bazında, sızıntı kontrolü yapıldı
- [ ] Zor senaryolar ve nesnesiz sahneler mevcut ve etiketli
- [ ] Etiketleme kuralları yazılı, kalite kontrolü yapıldı
- [ ] Tracker'lar ortak tespitlerle karşılaştırıldı
- [ ] Parametreler yalnızca doğrulama setinde ayarlandı
- [ ] Basit bir baseline dahil edildi
- [ ] Uçtan uca gecikme p95/p99 ile raporlandı
- [ ] Senaryo kırılımı ve güven aralıkları verildi
- [ ] Yapılandırma, sürümler ve ham çıktılar saklandı
