# Tekli Nesne Takibi (SOT) Benchmark Kriterleri

Hedef ilk karede bir kutuyla verilir; tracker sonraki karelerde yalnızca bu hedefi bulur. Benchmark üç soruyu yanıtlamalı: **Ne kadar doğru? Hedefi ne zaman kaybediyor? Hedef donanımda yetişiyor mu?**

## 1. Metrikler

| Metrik | Ne ölçer |
|---|---|
| **Success AUC** (ana metrik) | Tüm IoU eşikleri boyunca başarı oranı |
| **Normalized Precision** | Hedef boyutuna göre normalize edilmiş merkez hatası |
| **SR@0.75** | Kutunun hedefe ne kadar sıkı oturduğu |
| **Kayıp oranı** | Hedefin kaybedildiği videoların oranı (ör. hedef görünürken art arda 10 karede IoU < 0.1) |
| **Yeniden yakalama** | Kaybolup dönen hedefin bulunma oranı ve süresi |
| **TNR** | Hedef yokken doğru şekilde "yok" deme oranı |
| **Gecikme (p50 / p95)** | Kare başına süre, batch = 1 |

Ortalama FPS tek başına yetmez: ara sıra yaşanan yavaşlamaları gizler.

## 2. Test verisi

- **Zorluklar:** örtüşme, kadrajdan çıkma, benzer nesneler, hızlı hareket, ölçek değişimi, küçük hedef, düşük ışık, kamera hareketi. Videoları bunlara göre etiketleyin.
- **Bölme:** video veya sahne bazında yapın; aynı kaydın kareleri hem eğitimde hem testte olmasın.
- **Etiket:** her karede kutu ve "hedef yok" bilgisi bulunsun. Örtüşmede kutunun neyi kapsadığını yazılı kurala bağlayın.
- **Kaynak:** LaSOT ve GOT-10k literatürle karşılaştırma sağlar; asıl kararı kendi ortamınızdan toplanmış videolarla verin.

## 3. Protokol

- İlk karede başlatın, sona kadar müdahale etmeyin (OPE). İlk kareyi skora katmayın.
- Tüm yöntemlere aynı ilk kutuyu verin.
- Hedef görünürken tahmin yoksa IoU = 0 sayın. Hedefin görünmediği kareleri TNR ile ayrı değerlendirin.
- Skoru önce video içinde, sonra videolar arasında ortalayın.
- Parametreleri yalnızca doğrulama setinde ayarlayın ve tüm videolarda sabit tutun.
- Basit bir baseline ekleyin (ör. CSRT) ve hiç hareket etmeyen "sabit kutu" ile alt sınırı görün.

## 4. Gerçek kullanım testleri

- **Kusurlu başlatma:** ilk kutuyu ±%10 ve ±%20 kaydırın, ayrıca gerçek dedektör kutusuyla deneyin.
- **Gerçek zaman:** tracker yetişemediğinde kareleri atlayın; yavaşlığın doğruluğa etkisi görünür.
- **Bozulma:** düşük FPS, kare kaybı, bulanıklık ve sıkıştırma ekleyin.

Hızı hedef donanımda ölçün, ısınma karelerini saymayın, başlatma süresini ayrı verin.

## 5. Raporlama

| Yöntem | Success AUC ↑ | Norm. Prec. ↑ | SR@0.75 ↑ | Kayıp oranı ↓ | p95 (ms) ↓ | Bellek ↓ |
|---|---|---|---|---|---|---|
| Sabit kutu | | | | | | |
| Baseline | | | | | | |
| Aday | | | | | | |

- Success AUC'yi zorluk türüne göre ayrıca kırın ve en kötü videoları listeleyin.
- Güven aralığını kareler değil **videolar** üzerinden hesaplayın.
- Kod commit'ini, model sürümünü, donanımı ve kare bazında ham çıktıları saklayın.

**Karar:** Önce zorunlu eşikleri uygulayın (ör. 30 FPS için p95 < 33 ms), kalanları Success AUC ve kayıp oranına göre sıralayın. Eşikleri deneylerden önce belirleyin.
