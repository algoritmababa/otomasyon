# Tekli Nesne Takibi: 5 Temel Metrik

Her metrik **bir frame setinin tamamı** için tek bir not üretir. Notlar 0 ile 1 arasındadır; hepsinde yüksek olan iyidir. Test kuralları ve frame seti seçimi için: [object-tracking-benchmark.md](object-tracking-benchmark.md)

| Metrik | Yanıtladığı soru |
|---|---|
| **Success AUC** (ana ölçüm) | Kutular set boyunca ortalama ne kadar örtüştü? |
| **Normalized Precision** | Kutunun merkezi hedefe ne kadar yakın kaldı? |
| **Precision (kesinlik)** | Tracker'ın verdiği kutuların kaçı doğru? |
| **Recall (duyarlılık)** | Hedefin göründüğü frame'lerin kaçında hedef doğru bulundu? |
| **F1** | Precision ve recall birlikte ne kadar iyi? |

## Ortak örnek

Beş metrik de aşağıdaki 10 frame üzerinden hesaplanacak. İlk kutunun verildiği başlangıç frame'i nota katılmadığı için tabloda yoktur.

| Frame | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| **Hedef görünüyor mu?** | Evet | Evet | Evet | Evet | Evet | Evet | Evet | Evet | Hayır | Hayır |
| **Tracker kutu verdi mi?** | Evet | Evet | Evet | Evet | Evet | Evet | Hayır | Hayır | Evet | Hayır |
| **IoU** | 0,9 | 0,8 | 0,8 | 0,7 | 0,6 | 0,2 | 0 | 0 | – | – |
| **Normalize merkez hatası** | 0,02 | 0,05 | 0,05 | 0,10 | 0,15 | 0,40 | yok | yok | – | – |

- **IoU** = iki kutunun ortak alanı / iki kutunun birlikte kapladığı alan. 1 birebir aynı, 0 hiç değmiyor.
- **Normalize merkez hatası** = merkezler arasındaki mesafenin hedefin boyutuna oranı. 0,10, merkezin hedef boyutunun yaklaşık %10'u kadar kaydığını gösterir.

## 1. Success AUC

0 ile 1 arasındaki her IoU eşiği için "frame'lerin kaçı bu eşiği aşıyor?" diye bakılır ve oranların ortalaması alınır. Sonuç, hedefin göründüğü frame'lerdeki **IoU ortalamasına çok yakındır**.

**Örnek:** (0,9 + 0,8 + 0,8 + 0,7 + 0,6 + 0,2 + 0 + 0) / 8 = **0,50**

**Ne söyler?** Kutunun hem yerinin hem boyutunun genel doğruluğunu. Hatanın hangi frame'de olduğunu söylemez.

## 2. Normalized Precision

Aynı yöntem merkez hatasına uygulanır: 0 ile 0,5 arasındaki her eşik için "frame'lerin kaçında hata bu eşiğin altında?" diye bakılır ve oranların ortalaması alınır. Hatası 0 olan frame 1 puan, 0,5 ve üzeri olan 0 puan katkı yapar:

```text
Frame puanı ≈ 1 − (normalize merkez hatası / 0,5)     (en az 0)
```

**Örnek:** (0,96 + 0,90 + 0,90 + 0,80 + 0,70 + 0,20 + 0 + 0) / 8 ≈ **0,56**

**Ne söyler?** Tracker'ın hedefin yerini bulup bulmadığını. Bu not yüksek, Success AUC düşükse yer doğru, kutu boyutu yanlış olabilir.

## 3. Precision (kesinlik)

Hedef görünürken IoU'su 0,5'ten büyük olan kutu **doğru** sayılır.

```text
Precision = doğru kutu sayısı / tracker'ın kutu verdiği frame sayısı
```

**Örnek:** 7 frame'de kutu verildi (1–6 ve 9), 5'i doğru (1–5): 5 / 7 ≈ **0,71**

**Düşükse:** Tracker yanlış yeri veya olmayan bir hedefi gösteriyor.

## 4. Recall (duyarlılık)

```text
Recall = doğru kutu sayısı / hedefin göründüğü frame sayısı
```

**Örnek:** Hedef 8 frame'de görünüyor, 5'inde doğru bulundu: 5 / 8 ≈ **0,63**

**Düşükse:** Tracker görünen hedefi kaçırıyor.

## 5. F1

```text
F1 = 2 × Precision × Recall / (Precision + Recall)
```

**Örnek:** 2 × 0,714 × 0,625 / (0,714 + 0,625) ≈ **0,67**

**Ne söyler?** İkisi arasındaki dengeyi. Biri kötüyse F1 de düşer; yalnızca emin olduğunda kutu veren veya sürekli kutu veren bir tracker avantaj sağlayamaz.

## Dikkat edilecekler

- **Precision ile Normalized Precision farklıdır.** Birincisi doğru kutuları sayar, ikincisi merkez mesafesine bakar.
- **Precision, recall ve F1 bazen aynı çıkar.** Hedef her frame'de görünüyor ve tracker her frame'de kutu veriyorsa üçü eşittir. Farkları, hedefin kaybolduğu setlerde ve "yok" diyebilen tracker'larda ortaya çıkar.
- **Hedefin görünmediği frame'ler** Success AUC ve Normalized Precision'a katılmaz; precision hesabında ise kalır, çünkü orada verilen kutu yanlıştır.
- **Tracker bir sette hiç kutu vermediyse** precision, recall ve F1'i 0 sayın.
- **Birden fazla set varsa** her metriği set başına hesaplayıp setlerin ortalamasını alın.
- **Eşikleri rapora yazın:** doğru kutu için IoU > 0,5, Normalized Precision için 0–0,5 aralığı.

## Rapor tablosu

| Yöntem | Success AUC ↑ | Norm. Precision ↑ | Precision ↑ | Recall ↑ | F1 ↑ |
|---|---|---|---|---|---|
| *Yukarıdaki örnek* | 0,50 | 0,56 | 0,71 | 0,63 | 0,67 |
| Yöntem A | | | | | |
| Yöntem B | | | | | |
