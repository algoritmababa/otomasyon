# Tekli Nesne Takibi (SOT) Benchmark Kriterleri

Bu doküman, tekli nesne takibi (Single Object Tracking, SOT) performansını ölçecek bir benchmark tasarlanırken dikkat edilmesi gereken kriterleri özetler.

**Görev tanımı:** Hedef ilk karede bir kutu (veya maske) ile verilir; tracker sonraki karelerde yalnızca bu hedefi bulur. Hedefin sınıfı önceden bilinmeyebilir. Bu nedenle çoklu nesne takibine ait HOTA, MOTA, IDF1 ve IDSW bu benchmark'ın metrikleri değildir.

## Özet: en kritik 7 kural

1. **Tek metriğe güvenmeyin.** Success AUC, normalized precision ve hedef kaybını birlikte raporlayın.
2. **Protokolü sabitleyin.** Tek başlatmalı ve yeniden başlatmalı sonuçlar birbiriyle karşılaştırılamaz.
3. **Başlatma hassasiyetini ölçün.** Gerçek kullanımda ilk kutu kusursuz olmaz.
4. **Hedefin görünmediği kareleri ayrı değerlendirin.** Tracker "hedef yok" diyebiliyor mu?
5. **Gecikmeyi hedef donanımda ölçün.** Ortalama FPS'in yanında p95/p99 gecikmeyi verin.
6. **Veriyi video bazında bölün,** mümkünse testte eğitimde görülmemiş nesne sınıfları bulundurun.
7. **Parametreleri test setinde ayarlamayın.** Ayar yalnızca doğrulama setinde yapılır.

## 1. Kapsamı tanımlayın

| Soru | Neden önemli |
|---|---|
| Kısa süreli mi, uzun süreli mi? | Uzun sürelide hedef kaybolup dönebilir; yokluk tespiti ve yeniden yakalama gerekir |
| Hedef sınıfı belli mi, rastgele mi? | Rastgele hedefte görülmemiş sınıflara genelleme ölçülmeli |
| İlk kutu nereden geliyor? | Operatör veya dedektör kutusu, elle yapılmış etiketten daha gürültülüdür |
| Çıktı kutu mu, döndürülmüş kutu mu, maske mi? | IoU hesabı ve etiketleme maliyeti değişir |
| Kamera sabit mi, hareketli mi? | Ani kamera hareketi hedefi arama bölgesinin dışına çıkarabilir |
| Çıktı bir kontrol döngüsüne mi giriyor (gimbal, robot, drone)? | Gecikme, merkez hatası ve titreme IoU'dan daha belirleyici olabilir |

## 2. Doğruluk metrikleri

### 2.1 Temel metrikler

| Metrik | Ne ölçer | Dikkat edilecek nokta |
|---|---|---|
| **Success AUC** | IoU eşikleri (0–1) boyunca başarı oranının eğri altı alanı | Ana metrik olarak önerilir |
| **AO** | Tüm karelerdeki ortalama IoU | Success AUC'ye çok yakındır; ikisini bağımsız kanıt saymayın |
| **SR@0.5 / SR@0.75** | IoU'su eşiği aşan karelerin oranı | 0.75, kutunun ne kadar sıkı oturduğunu gösterir |
| **Precision (P@20px)** | Merkez hatası 20 pikselin altında olan karelerin oranı | Çözünürlüğe ve nesne boyutuna bağlıdır; tek başına kullanmayın |
| **Normalized Precision** | Hedef boyutuna göre normalize edilmiş merkez hatası | Farklı boyut ve çözünürlükleri karşılaştırırken tercih edin |

```text
IoU_t   = |Tahmin_t ∩ Gerçek_t| / |Tahmin_t ∪ Gerçek_t|
AO      = (1/N) · Σ IoU_t
SR@τ    = (1/N) · |{t : IoU_t > τ}|
Merkez hatası_t = ||c_tahmin - c_gerçek||₂
```

### 2.2 Dayanıklılık ve hedef kaybı

Ortalama IoU, "hep biraz kayık" bir tracker ile "yarıya kadar kusursuz, sonra hedefi kaybeden" tracker'ı aynı gösterebilir. Bu yüzden ayrıca ölçün:

- **Kayıp oranı:** Hedefin kaybedildiği videoların oranı. Kaybı açıkça tanımlayın (ör. hedef görünürken art arda 10 karede IoU < 0.1).
- **İlk kayba kadar geçen süre:** Kare veya saniye cinsinden.
- **Accuracy / Robustness / EAO:** VOT kısa süreli protokolünün metrikleri. Yalnızca o protokolle hesaplandığında anlamlıdır.
- **Yanlış hedefe geçiş:** Benzer bir nesneye kayma ile arka plana sürüklenmeyi (drift) ayrı sayın; çözümleri farklıdır.

### 2.3 Uzun süreli takip

Hedefin kadrajdan çıktığı veya tamamen örtüldüğü videolarda:

- **Tracking precision / recall / F-score:** Tracker'ın verdiği güven skoruna göre hesaplanır. Precision tahmin verilen, recall hedefin göründüğü kareler üzerinden ortalama IoU'dur.
- **TPR / TNR:** Hedef varken doğru bulma / yokken doğru şekilde "yok" deme oranı.
- **Yeniden yakalama oranı ve süresi:** Hedef geri döndüğünde kaç videoda, kaç karede bulunuyor?
- **Güven skoru kalitesi:** Skor, takip bozulduğunda gerçekten düşüyor mu? Uygulamada alarm veya yeniden başlatma buna dayanır.

### 2.4 Uygulamaya özel metrikler

- Titreme (jitter): sabit hedefte merkez ve boyutun kareler arası oynaması
- Merkez hatasının p95 değeri ve en büyük değeri
- Boyut/ölçek tahmin hatası
- Hedefin güvenli bölge içinde (ör. gimbal görüş alanı) tutulduğu sürenin oranı

## 3. Değerlendirme protokolü

### 3.1 Çalıştırma biçimi

| Protokol | Nasıl çalışır | Ne zaman |
|---|---|---|
| **Tek başlatma (OPE)** | İlk karede başlatılır, sona kadar müdahale edilmez | Varsayılan seçim; gerçek kullanıma yakın |
| **Kayıptan sonra yeniden başlatma** | Kayıpta gerçek kutuyla yeniden başlatılır | Videonun tamamından yararlanmak için |
| **Çoklu başlangıç noktası** | Aynı video farklı karelerden başlatılır | Başlangıç karesine bağımlılığı azaltmak için |

OPE'de erken kayıp tüm videonun skorunu düşürür. Bu yüzden OPE'yi çoklu başlangıçla desteklemek iyi bir tercihtir.

### 3.2 Başlatma hassasiyeti

İlk kutuyu kontrollü biçimde bozup skor düşüşünü raporlayın:

- Merkezi hedef boyutunun ±%10 ve ±%20'si kadar kaydırma
- Boyutu 0.8× ve 1.2× ölçekleme
- Gerçek sistemde kullanılacak dedektörün kutusuyla başlatma

### 3.3 Önceden yazılı hale getirilecek kurallar

- İlk kare skora dahil mi? Kutu verildiği için dışarıda bırakılması önerilir.
- Hedefin görünmediği kareler nasıl sayılıyor? Konum metriklerinden çıkarıp yokluk metrikleriyle ayrıca değerlendirin.
- Tahmin üretilmeyen kareler: hedef görünüyorsa IoU = 0 sayın, kareyi atlamayın.
- Ortalama nasıl alınıyor? Önce video içinde, sonra videolar arasında ortalama almak uzun videoların baskınlığını önler.
- Tracker gelecekteki kareleri göremez ve ilk kare dışında gerçek etiket kullanamaz.
- Parametreler tüm videolarda aynıdır; video bazında ayar yapılmaz.

Metrikleri baştan yazmak yerine yerleşik araçları kullanın: [GOT-10k toolkit](https://github.com/got-10k/toolkit), [VOT toolkit](https://github.com/votchallenge/toolkit) veya [PyTracking](https://github.com/visionml/pytracking).

## 4. Hız ve kaynak kullanımı

| Ölçüm | Nasıl raporlanmalı |
|---|---|
| **Kare başına gecikme** | Ortalama, p50, p95, p99 (ms); batch = 1 |
| **Başlatma süresi** | İlk kare ayrı verilir; şablon çıkarma veya çevrimiçi eğitim uzun sürebilir |
| **Aşama kırılımı** | Decode, kırpma/ön işleme, model, son işleme, şablon/model güncelleme |
| **Bellek** | Tepe RAM ve VRAM; uzun videoda artış |
| **Model maliyeti** | Parametre sayısı ve FLOPs; gecikme ölçümünün yerine geçmez |
| **Güç ve ısı** | Uç (edge) cihazlarda, uzun süreli çalışmada |

- Isınma (warm-up) çalıştırmalarını ölçüme katmayın.
- GPU'da zamanlayıcıyı okumadan önce senkronize edin (ör. `torch.cuda.synchronize()`).
- Çevrimiçi güncelleme yapan tracker'larda bazı kareler çok daha yavaştır; ortalama FPS bunu gizler.
- **Gerçek zamanlı testi ayrıca yapın:** Tracker yetişemediğinde aradaki kareler atlansın ve o anın gerçek konumu son üretilen tahminle karşılaştırılsın. Yavaş tracker'da hedef kareler arasında daha çok yer değiştirir, dolayısıyla doğruluk da düşer.

## 5. Veri seti

### 5.1 Kapsanması gereken zorluklar

Her videoyu, mümkünse her kareyi, şu özelliklerle etiketleyin:

- Kısmi ve tam örtüşme (süresiyle birlikte)
- Kadrajdan çıkma ve geri girme
- **Benzer nesneler (distractor)**
- Hızlı hareket ve hareket bulanıklığı
- Ölçek ve en-boy oranı değişimi
- Şekil değiştirme, dönme, bakış açısı değişimi
- Küçük hedef (piksel alanıyla tanımlı)
- Işık değişimi, gece, yağmur, sis
- Karmaşık veya hedefe benzeyen arka plan
- Kamera hareketi, düşük FPS, sıkıştırma bozulması

### 5.2 Veri bölme ve temsil

- Bölmeyi video, tercihen kaynak/sahne bazında yapın; aynı kaydın parçaları iki tarafa düşmemeli.
- Hedef sınıfı önceden belli değilse testte eğitimde bulunmayan sınıflar kullanın.
- Hazır ağırlıkların hangi veri setleriyle eğitildiğini ve test videolarıyla çakışmadığını kontrol edin.
- Az sayıda uzun video yerine **çok sayıda ve çeşitli video** tercih edin; uzun süreli takip için ayrı bir alt küme ayırın.
- Video süresi, FPS, çözünürlük ve hedef boyutu dağılımı üretim ortamını temsil etmeli.

### 5.3 Etiket kalitesi

- Her kare için en az: kutu, "hedef yok" ve "örtülü" bayrakları.
- Yazılı kural koyun: örtüşmede kutu görünen kısmı mı, tamamını mı kapsar? Uzantılar (kuyruk, anten, taşınan eşya) dahil mi?
- Seyrek etiketleyip ara kareleri enterpolasyonla dolduruyorsanız hızlı hareketli bölümleri elle kontrol edin.
- Bir kısmı iki kişiye etiketletip aralarındaki IoU'yu ölçün. Küçük hedeflerde birkaç piksellik fark bile IoU'yu ciddi düşürür; bu değer pratik tavanı gösterir.

### 5.4 Hazır veri setleri

| Veri seti | Öne çıkan yönü |
|---|---|
| **OTB100** | Klasik ve küçük; skorlar doygunluğa yaklaştığı için tek başına yetersiz |
| **LaSOT** | Uzun videolar, hedefin kaybolduğu kareler |
| **GOT-10k** | Eğitim ve testte ayrık sınıflar; test sonuçları sunucu üzerinden hesaplanır |
| **TrackingNet** | Büyük ölçekli, gerçek ortam videoları; test sonuçları sunucu üzerinden hesaplanır |
| **UAV123 / UAV20L** | Havadan çekim / uzun süreli havadan takip |
| **NfS** | Yüksek kare hızlı videolar, hızlı hareket |
| **VOT** | Her yıl yenilenen yarışma; kendine özgü protokol |

Başlangıç önerisi: **LaSOT + GOT-10k + kendi ortamınızdan toplanmış test seti.** Hazır setler literatürle karşılaştırma sağlar, kendi verinizin yerini tutmaz. Lisansları, özellikle ticari kullanım koşullarını kontrol edin.

## 6. Adil karşılaştırma

- **Aynı başlatma:** Tüm yöntemlere birebir aynı ilk kutu verilir (bozulmuş kutular dahil).
- **Eğitim verisi:** Ek veri kullanan yöntemleri işaretleyin. GOT-10k'nın kendi protokolü yalnızca kendi eğitim setinin kullanılmasını ister.
- **Model boyutu ve girdi çözünürlüğü:** Arama bölgesi boyutu ile backbone'u tabloda belirtin; benzer hızdaki modelleri karşılaştırın.
- **Ayar bütçesi:** Her yönteme benzer parametre arama hakkı tanıyın.
- **Baseline:** Farklı aileler ekleyin; ör. CSRT veya KCF (klasik), SiamFC (Siamese), OSTrack (transformer).
- **Alt sınır kontrolü:** İlk kutuyu hiç hareket ettirmeyen "sabit kutu" yöntemini de çalıştırın. Skoru yüksekse veri seti fazla kolaydır.

## 7. İstatistiksel güvenilirlik

- Bağımsız örnek birimi kare değil **videodur**; güven aralığını videolar üzerinden bootstrap ile hesaplayın.
- Yöntemleri aynı videolarda eşleştirilmiş olarak karşılaştırın; güven aralığı sıfırı içeren farkı "iyileşme" diye sunmayın.
- Rastgelelik içeren tracker'ları (ör. çevrimiçi eğitim yapanları) birden fazla kez çalıştırıp ortalama ± standart sapma verin.
- Ortalamanın yanında en kötü videoları listeleyip kayıp nedenini inceleyin.

## 8. Dayanıklılık testleri

Temiz veriye kontrollü bozulma ekleyip skor düşüşünü ölçün:

- FPS düşürme (ör. 30 → 15 → 5) ve rastgele kare kaybı
- Çözünürlük düşürme, gürültü, bulanıklık, sıkıştırma
- Hedefin üzerine yapay örtü ekleme (farklı oran ve süreler)
- Ani kamera sıçraması (görüntüyü birkaç kare kaydırma)
- Uzun çalışma: şablon güncellemenin zamanla hedeften sapması, bellek artışı

## 9. Tekrarlanabilirlik

Her sonuçla birlikte kaydedin:

- Kod commit'i, model ağırlıklarının hash'i, yapılandırma dosyası
- Veri seti sürümü, video listesi, kullanılan ilk kutular
- Donanım, sürücü, kütüphane sürümleri, hassasiyet (FP32/FP16/INT8)
- Seed değerleri
- **Kare bazında ham çıktı:** kutu, güven skoru ve süre

## 10. Örnek rapor şablonu

**Genel sonuç** (OPE, batch = 1)

| Yöntem | Success AUC ↑ | Norm. Prec. ↑ | SR@0.75 ↑ | Kayıp oranı ↓ | p95 gecikme (ms) ↓ | Tepe VRAM ↓ |
|---|---|---|---|---|---|---|
| Sabit kutu | | | | | | |
| Baseline | | | | | | |
| Aday A | | | | | | |

**Zorluk kırılımı** (Success AUC)

| Yöntem | Örtüşme | Benzer nesne | Hızlı hareket | Ölçek değişimi | Küçük hedef | Düşük ışık |
|---|---|---|---|---|---|---|
| Baseline | | | | | | |
| Aday A | | | | | | |

**Başlatma ve gerçek zaman etkisi** (Success AUC)

| Yöntem | Temiz ilk kutu | ±%10 kayma | ±%20 kayma | Dedektör kutusu | Gerçek zamanlı (kare atlamalı) |
|---|---|---|---|---|---|
| Baseline | | | | | |
| Aday A | | | | | |

**Uzun süreli alt küme**

| Yöntem | F-score ↑ | TPR ↑ | TNR ↑ | Yeniden yakalama oranı ↑ | Yeniden yakalama süresi ↓ |
|---|---|---|---|---|---|
| Baseline | | | | | |
| Aday A | | | | | |

Karar verirken önce **zorunlu eşikleri** uygulayın (ör. hedef donanımda p95 gecikme kare süresinin altında: 30 FPS için yaklaşık 33 ms), kalan adayları Success AUC ve kayıp oranına göre sıralayın.

## 11. Kontrol listesi

- [ ] Kısa/uzun süreli ayrımı, hedef türü ve hedef donanım tanımlı
- [ ] Ana metrik ve kabul eşikleri deneylerden **önce** belirlendi
- [ ] Protokol (OPE / yeniden başlatma) sabit ve yazılı
- [ ] İlk kare, görünmeyen hedef ve eksik tahmin kuralları yazılı
- [ ] "Kayıp" tanımı sayısal olarak verildi
- [ ] Bölme video bazında, eğitim verisi çakışması kontrol edildi
- [ ] Zorluk özellikleri ve "hedef yok" bayrakları etiketli
- [ ] Bozulmuş ilk kutuyla başlatma testi yapıldı
- [ ] Sabit kutu ve en az bir gerçek baseline dahil edildi
- [ ] Gecikme batch = 1 ile p95/p99 olarak, başlatma süresi ayrı raporlandı
- [ ] Gerçek zamanlı (kare atlamalı) test yapıldı
- [ ] Zorluk kırılımı ve güven aralıkları verildi
- [ ] Yapılandırma, ilk kutular ve ham çıktılar saklandı
