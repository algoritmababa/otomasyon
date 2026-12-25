# Tekli Nesne Takibi Benchmark Kriterleri

Bu doküman, görüntü işleme bilgisi olmayan okurlar için yazılmıştır. Değerlendirme **frame seti bazlıdır**: tracker tek tek görüntülerde değil, sıralı bir frame setinin tamamında sınanır.

## 1. Temel fikir

**Frame:** Tek bir görüntü (kare).

**Frame seti:** Aynı sahneden art arda alınmış, **sırası belli** frame'ler. Örneğin bir klasördeki `0001.png`, `0002.png`, `0003.png`... dosyaları.

**Tekli nesne takibi:** Setin ilk frame'inde hedefin etrafına bir kutu çizilir. **Tracker (takipçi)** adı verilen yazılım, setin sonuna kadar her frame'de bu kutuyu kendisi çizer.

**Benchmark:** Farklı tracker'ları aynı frame setlerinde, aynı kurallarla sınava sokmaktır.

**Neden frame seti bazlı?** Frame'ler birbirinden bağımsız değildir. Tracker her frame'de bir öncekinden devam eder; hedefi bir kez kaybederse sonraki frame'lerin çoğu da yanlış olur. Bu yüzden asıl soru "bu frame doğru mu?" değil, **"tracker bu seti sonuna kadar götürebildi mi?"** sorusudur.

## 2. Değerlendirme akışı

```text
Her frame seti için:   ilk kutuyu ver → son frame'e kadar çalıştır → setin notlarını çıkar
Tüm frame setleri:     set notlarını birleştir → tracker'ları karşılaştır
```

Her frame için puan hesaplanır, ama bunlar ara değerdir. Raporlanan sonuç **frame seti başına bir satır** ve **tüm setlerin özetidir**.

## 3. Bir frame setinin notu

### Ara değer: IoU

Her frame'de tracker'ın kutusu, insan tarafından doğrulanmış **referans kutuyla** karşılaştırılır:

```text
IoU = iki kutunun ortak alanı / iki kutunun birlikte kapladığı alan
```

1 birebir aynı, 0 hiç değmiyor demektir. Örnek: alanı 100 olan kutu %10 yana kayarsa ortak alan 90, birlikte kapladıkları alan 110 olur; IoU = 90 / 110 ≈ 0,82.

### Frame seti başına ölçümler

| Ölçüm | Frame seti için yanıtladığı soru | İyi olan |
|---|---|---|
| **Success AUC** (ana ölçüm) | Kutular set boyunca ortalama ne kadar örtüştü? Pratikte setteki IoU'ların ortalamasına çok yakındır | Yüksek |
| **Normalized Precision** | Kutunun merkezi set boyunca hedefe ne kadar yakın kaldı? | Yüksek |
| **Precision (kesinlik)** | Tracker'ın verdiği kutuların kaçı doğru? | Yüksek |
| **Recall (duyarlılık)** | Hedefin göründüğü frame'lerin kaçında hedef doğru bulundu? | Yüksek |
| **F1** | Precision ve recall birlikte ne kadar iyi? | Yüksek |
| **Kayıp** | Hedef bu sette kaybedildi mi, kaçıncı frame'de? | Hayır |
| **p95 gecikme** | Frame'lerin %95'i en fazla kaç milisaniyede işlendi? | Düşük |

Hedefin kaybolup geri geldiği setlerde iki soru daha sorulur: **Yeniden yakalandı mı, kaç frame sonra?** Hedef yokken tracker **"yok" diyebildi mi**, yoksa başka bir şeyi mi gösterdi?

**Kayıp tanımı (örnek):** Hedef görünürken IoU'nun art arda 10 frame'de 0,1'in altında kalması. Kayıp, bu 10 frame'in ilkinde başlamış sayılır.

### Precision, recall ve F1

Bir kutu, hedef görünürken IoU'su 0,5'ten büyükse **doğru** sayılır.

```text
Precision = doğru kutu sayısı / tracker'ın kutu verdiği frame sayısı
Recall    = doğru kutu sayısı / hedefin göründüğü frame sayısı
F1        = 2 × Precision × Recall / (Precision + Recall)
```

**Örnek:** 100 frame'lik bir sette hedef 80 frame'de görünüyor, 20 frame'de yok. Tracker 75 frame'de kutu veriyor:

| Durum | Frame sayısı |
|---|---|
| Hedef var, kutu doğru | 60 |
| Hedef var, kutu yanlış yerde | 5 |
| Hedef var, tracker "yok" diyor | 15 |
| Hedef yok, tracker yine de kutu veriyor | 10 |
| Hedef yok, tracker "yok" diyor | 10 |

- **Precision** = 60 / 75 = **0,80**
- **Recall** = 60 / 80 = **0,75**
- **F1** = 2 × 0,80 × 0,75 / (0,80 + 0,75) ≈ **0,77**

Precision düşükse tracker olmayan veya yanlış yeri hedef sanıyordur; recall düşükse görünen hedefi kaçırıyordur. F1 ikisinden düşük olana yakın çıkar, yani biri kötüyse diğeri onu gizleyemez.

**Ne zaman işe yarar?** Hedefin kaybolduğu setlerde ve "yok" diyebilen tracker'larda. Hedef her frame'de görünüyor ve tracker her frame'de kutu veriyorsa iki payda da eşit olur; precision, recall ve F1 aynı sayıyı verir.

**Karıştırmayın:** Normalized Precision farklı bir ölçümdür; kutunun doğru olup olmadığına değil, merkezler arasındaki mesafeye bakar.

### Örnek: hedefin kaybedildiği bir set

| Frame | 1–60 | 61–70 | 71–100 |
|---|---|---|---|
| **Ne oluyor?** | Hedef açıkta | Hedefin önüne araç giriyor | Araç geçti, hedef yine görünüyor |
| **IoU** | 0,8 | 0,4 | 0,0 |

- **Success AUC** ≈ (60 × 0,8 + 10 × 0,4 + 30 × 0) / 100 = **0,52**
- **Kayıp:** evet, 71. frame'de; tracker aracın peşinden gitti

Hesap kolay olsun diye burada ilk frame de sayılmıştır; gerçek testte nota katılmaz (bkz. 6. bölüm).

Yalnızca 0,52'ye bakan biri "orta derecede bir takip" sanır. Oysa tracker 60 frame boyunca çok iyi çalışmış, sonra hedefi tamamen kaybetmiştir. Bu yüzden not ile kayıp bilgisi birlikte verilir.

## 4. Tüm frame setlerinin özeti

| Frame seti | Frame sayısı | Success AUC | Kayıp |
|---|---|---|---|
| Açık yol | 3.000 | 0,80 | Hayır |
| Örtüşme | 300 | 0,30 | Evet |
| Gece | 300 | 0,55 | Hayır |
| **Özet** | | **0,55** | **1 / 3 set (%33)** |

**Her frame seti eşit sayılır.** Özet, set notlarının ortalamasıdır: (0,80 + 0,30 + 0,55) / 3 = 0,55. Bütün frame'ler tek havuzda toplansaydı sonuç yaklaşık 0,74 çıkardı; uzun ve kolay olan ilk set, diğer ikisindeki sorunu gizlerdi.

## 5. Test için frame setleri

Her seti içerdiği zorlukla etiketleyin ve her zorluktan birden fazla set bulundurun:

- **Örtüşme:** hedefin önüne bir şey geçiyor
- **Kadrajdan çıkma:** hedef görüntüden çıkıp geri geliyor
- **Benzer nesneler:** hedefe benzeyen başka nesneler var
- **Hızlı hareket:** hedef bulanıklaşıyor
- **Boyut değişimi:** hedef yaklaşıyor veya uzaklaşıyor
- **Küçük hedef**
- **Zor ışık:** gece, gölge, karşıdan güneş
- **Kamera hareketi**

Dikkat edilecekler:

- **Sırayı koruyun.** Frame'leri karıştırmayın, aradan silmeyin; takip sürekliliğe dayanır. Dosya adlarını `0001`, `0002` gibi sıfırla doldurun, yoksa `10` numaralı frame `2`'den önce okunabilir.
- **Frame'ler arası süreyi kaydedin** (ör. saniyede 30 frame). Aralık büyüdükçe hedef iki frame arasında daha çok yer değiştirir ve takip zorlaşır.
- **Çok sayıda farklı set, az sayıda uzun setten iyidir.** Sonuca güven veren, toplam frame sayısı değil, farklı set sayısıdır.
- **Ayar ve test setlerini ayırın.** Aynı frame setinin bir yarısıyla ayar yapıp diğer yarısıyla test etmeyin.
- **Kendi kameranızdan setler kullanın.** LaSOT ve GOT-10k gibi hazır veri setleri yalnızca başkalarıyla kıyas içindir.

## 6. Kurallar

- Her frame setinde bütün tracker'lara aynı ilk kutuyu verin.
- Set bitene kadar müdahale etmeyin, hedef kaybolsa bile.
- Yeni sete geçerken tracker'ı sıfırlayıp yeniden başlatın.
- İlk frame'i nota katmayın; cevabı zaten verilmiştir.
- Hedef görünürken tracker cevap vermezse o frame'in IoU'su 0 sayılır.
- Hedefin görünmediği frame'leri Success AUC'ye katmayın, ayrı değerlendirin.
- Hedefin görünmediği frame'lerde verilen kutular precision'ı düşürür; precision, recall ve F1 hesabında bu frame'leri çıkarmayın.
- Precision, recall ve F1'i her set için ayrı hesaplayıp ortalamasını alın. Tracker bir sette hiç kutu vermediyse üçünü de 0 sayın.
- Ayarları bütün setlerde aynı tutun.
- Hızı, sistemin çalışacağı gerçek cihazda ölçün; dosyayı diskten okuma süresini katmayın.
- Sistem canlı görüntüde çalışacaksa bir de gerçek zamanlı test yapın: tracker yetişemezse aradaki frame'ler atlansın.

## 7. Rapor ve karar

| Yöntem | Success AUC ↑ | Norm. Precision ↑ | Precision ↑ | Recall ↑ | F1 ↑ | Kayıp olan set ↓ | p95 (ms), en yavaş set ↓ |
|---|---|---|---|---|---|---|---|
| Sabit kutu | | | | | | | |
| CSRT | | | | | | | |
| Yeni yöntem | | | | | | | |

↑ yüksek olan iyi, ↓ düşük olan iyi. **Sabit kutu**, ilk kutuyu hiç oynatmayan yöntemdir; o bile yüksek not alıyorsa setler fazla kolaydır.

Bu tabloya set bazlı sonuçları (4. bölümdeki gibi) ve zorluk türüne göre ortalamaları ekleyin.

1. p95 gecikmesi sınırı aşanları eleyin (saniyede 30 frame'lik canlı görüntü için yaklaşık 33 ms).
2. Kalanları kayıp olan set sayısına ve Success AUC'ye göre karşılaştırın. Hedefin kaybolup döndüğü setlerde F1'e de bakın.
3. Karar vermeden önce en kötü setlerin frame'lerine bakın; hatanın nedenini sayılardan iyi anlatırlar.
