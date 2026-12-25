# Tekli Nesne Takibi: 5 Temel Metrik

| Metrik | Yanıtladığı soru |
|---|---|
| **IoU Mean** (ana ölçüm) | Kutular set boyunca ortalama ne kadar örtüştü? |
| **Normalized Precision** | Kutunun merkezi hedefe ne kadar yakın kaldı? |
| **Precision (kesinlik)** | Tracker'ın verdiği kutuların kaçı doğru? |
| **Recall (duyarlılık)** | Hedefin göründüğü frame'lerin kaçında hedef doğru bulundu? |
| **F1** | Precision ve recall birlikte ne kadar iyi? |

## 1. IoU Mean

IoU, tracker kutusu ile referans kutunun ne kadar örtüştüğünü gösterir: 1 birebir aynı, 0 hiç değmiyor demektir. IoU Mean, hedefin göründüğü frame'lerdeki IoU değerlerinin ortalamasıdır; tracker bu frame'lerden birinde kutu vermezse o frame'in IoU'su 0 sayılır.

```text
IoU      = iki kutunun ortak alanı / iki kutunun birlikte kapladığı alan
IoU Mean = IoU değerlerinin toplamı / hedefin göründüğü frame sayısı
```

## 2. Precision (kesinlik)

Hedef görünürken IoU'su 0,5'ten büyük olan kutu **doğru** sayılır.

```text
Precision = doğru kutu sayısı / tracker'ın kutu verdiği frame sayısı
```

## 3. Recall (duyarlılık)

```text
Recall = doğru kutu sayısı / hedefin göründüğü frame sayısı
```

## 4. F1

```text
F1 = 2 × Precision × Recall / (Precision + Recall)
```

**Ne söyler?** İkisi arasındaki dengeyi. Biri kötüyse F1 de düşer; yalnızca emin olduğunda kutu veren veya sürekli kutu veren bir tracker avantaj sağlayamaz.

## 5. Normalized Precision

Normalized Precision, tracker kutusunun merkezinin set boyunca hedefin merkezine ne kadar yakın kaldığını gösterir. Bunun için iki merkez arasındaki yatay ve dikey fark, referans kutunun genişliğine ve yüksekliğine bölünür; böylece küçük ve büyük hedefler adil biçimde karşılaştırılır.
