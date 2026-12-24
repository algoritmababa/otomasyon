# Tekli Nesne Takibi Benchmark Kriterleri

Bu doküman, görüntü işleme bilgisi olmayan okurlar için yazılmıştır. Değerlendirme **video bazlıdır**: tracker tek tek fotoğraflarda değil, baştan sona bir videoda (art arda gelen kareler dizisinde) sınanır.

## 1. Temel fikir

**Tekli nesne takibi:** Videonun ilk karesinde hedefin etrafına bir kutu çizilir. **Tracker (takipçi)** adı verilen yazılım, videonun sonuna kadar her karede bu kutuyu kendisi çizer.

**Benchmark:** Farklı tracker'ları aynı videolarda, aynı kurallarla sınava sokmaktır.

**Neden video bazlı?** Kareler birbirinden bağımsız değildir. Tracker her karede bir öncekinden devam eder; hedefi bir kez kaybederse sonraki karelerin çoğu da yanlış olur. Bu yüzden asıl soru "bu kare doğru mu?" değil, **"tracker bu videoyu sonuna kadar götürebildi mi?"** sorusudur.

## 2. Değerlendirme akışı

```text
Her video için:   ilk kutuyu ver → sonuna kadar çalıştır → videonun notlarını çıkar
Tüm videolar:     video notlarını birleştir → tracker'ları karşılaştır
```

Her kare için puan hesaplanır, ama bunlar ara değerdir. Raporlanan sonuç **video başına bir satır** ve **tüm videoların özetidir**.

## 3. Bir videonun notu

### Ara değer: IoU

Her karede tracker'ın kutusu, insan tarafından doğrulanmış **referans kutuyla** karşılaştırılır:

```text
IoU = iki kutunun ortak alanı / iki kutunun birlikte kapladığı alan
```

1 birebir aynı, 0 hiç değmiyor demektir. Örnek: alanı 100 olan kutu %10 yana kayarsa ortak alan 90, birlikte kapladıkları alan 110 olur; IoU = 90 / 110 ≈ 0,82.

### Video başına ölçümler

| Ölçüm | Video için yanıtladığı soru | İyi olan |
|---|---|---|
| **Success AUC** (ana ölçüm) | Kutular video boyunca ortalama ne kadar örtüştü? Pratikte videodaki IoU'ların ortalamasına çok yakındır | Yüksek |
| **Normalized Precision** | Kutunun merkezi video boyunca hedefe ne kadar yakın kaldı? | Yüksek |
| **Kayıp** | Hedef bu videoda kaybedildi mi, kaçıncı saniyede? | Hayır |
| **p95 gecikme** | Karelerin %95'i en fazla kaç milisaniyede işlendi? | Düşük |

Hedefin kaybolup geri geldiği videolarda iki soru daha sorulur: **Yeniden yakalandı mı, kaç saniyede?** Hedef yokken tracker **"yok" diyebildi mi**, yoksa başka bir şeyi mi gösterdi?

**Kayıp tanımı (örnek):** Hedef görünürken IoU'nun art arda 10 karede 0,1'in altında kalması.

### Örnek: 10 saniyelik bir video

| Saniye | 1–6 | 7 | 8–10 |
|---|---|---|---|
| **Ne oluyor?** | Hedef açıkta | Hedefin önüne araç giriyor | Araç geçti, hedef yine görünüyor |
| **IoU** | 0,8 | 0,4 | 0,0 |

- **Success AUC** ≈ (6 × 0,8 + 0,4 + 3 × 0) / 10 = **0,52**
- **Kayıp:** evet, 8. saniyede; tracker aracın peşinden gitti

Yalnızca 0,52'ye bakan biri "orta derecede bir takip" sanır. Oysa tracker 6 saniye çok iyi çalışmış, sonra hedefi tamamen kaybetmiştir. Bu yüzden not ile kayıp bilgisi birlikte verilir.

## 4. Tüm videoların özeti

| Video | Kare sayısı | Success AUC | Kayıp |
|---|---|---|---|
| Açık yol | 3.000 | 0,80 | Hayır |
| Örtüşme | 300 | 0,30 | Evet |
| Gece | 300 | 0,55 | Hayır |
| **Özet** | | **0,55** | **1 / 3 video (%33)** |

**Her video eşit sayılır.** Özet, video notlarının ortalamasıdır: (0,80 + 0,30 + 0,55) / 3 = 0,55. Bütün kareler tek havuzda toplansaydı sonuç yaklaşık 0,74 çıkardı; uzun ve kolay olan ilk video, diğer ikisindeki sorunu gizlerdi.

## 5. Test videoları

Her videoyu içerdiği zorlukla etiketleyin ve her zorluktan birden fazla video bulundurun:

- **Örtüşme:** hedefin önüne bir şey geçiyor
- **Kadrajdan çıkma:** hedef görüntüden çıkıp geri geliyor
- **Benzer nesneler:** hedefe benzeyen başka nesneler var
- **Hızlı hareket:** hedef bulanıklaşıyor
- **Boyut değişimi:** hedef yaklaşıyor veya uzaklaşıyor
- **Küçük hedef**
- **Zor ışık:** gece, gölge, karşıdan güneş
- **Kamera hareketi**

Dikkat edilecekler:

- **Videoları kesintisiz kullanın.** Kareleri karıştırmayın, aradan kare seçmeyin; takip sürekliliğe dayanır.
- **Çok sayıda farklı video, az sayıda uzun videodan iyidir.** Kare sayısı değil, video sayısı güven verir.
- **Ayar ve test videolarını ayırın.** Aynı videonun bir yarısıyla ayar yapıp diğer yarısıyla test etmeyin.
- **Kendi kameranızdan videolar kullanın.** LaSOT ve GOT-10k gibi hazır setler yalnızca başkalarıyla kıyas içindir.

## 6. Kurallar

- Her videoda bütün tracker'lara aynı ilk kutuyu verin.
- Video bitene kadar müdahale etmeyin, hedef kaybolsa bile.
- İlk kareyi nota katmayın; cevabı zaten verilmiştir.
- Hedef görünürken tracker cevap vermezse o karenin IoU'su 0 sayılır.
- Hedefin görünmediği kareleri Success AUC'ye katmayın, ayrı değerlendirin.
- Ayarları bütün videolarda aynı tutun.
- Hızı, sistemin çalışacağı gerçek cihazda ölçün.
- Canlı kullanım için bir de gerçek zamanlı test yapın: tracker yetişemezse aradaki kareler atlansın.

## 7. Rapor ve karar

| Yöntem | Success AUC ↑ | Norm. Precision ↑ | Kayıp olan video ↓ | p95 (ms), en yavaş video ↓ |
|---|---|---|---|---|
| Sabit kutu | | | | |
| CSRT | | | | |
| Yeni yöntem | | | | |

↑ yüksek olan iyi, ↓ düşük olan iyi. **Sabit kutu**, ilk kutuyu hiç oynatmayan yöntemdir; o bile yüksek not alıyorsa videolar fazla kolaydır.

Bu tabloya video bazlı sonuçları (4. bölümdeki gibi) ve zorluk türüne göre ortalamaları ekleyin.

1. p95 gecikmesi sınırı aşanları eleyin (30 FPS, yani saniyede 30 karelik canlı görüntü için yaklaşık 33 ms).
2. Kalanları kayıp olan video sayısına ve Success AUC'ye göre karşılaştırın.
3. Karar vermeden önce en kötü videoları izleyin; hatanın nedenini sayılardan iyi anlatırlar.
