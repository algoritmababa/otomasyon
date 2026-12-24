# Tekli Nesne Takibi Benchmark Kriterleri

Bu doküman, görüntü işleme bilgisi olmayan okurlar için yazılmıştır. Teknik terimler ilk geçtikleri yerde açıklanır; sonda kısa bir sözlük vardır.

## 1. Önce temel kavramlar

**Nesne takibi nedir?** Bir videoda seçilen nesneyi kare kare izlemektir. Kalabalıkta bir arkadaşınızı gözünüzle takip etmek gibi: önüne biri geçebilir, uzaklaşabilir veya ona benzeyen biriyle karışabilir. Bu işi yapan yazılıma **tracker (takipçi)** denir.

**Tekli takip (SOT) ne demek?** Yalnızca bir hedef vardır. İlk karede hedefin etrafına bir kutu çizip "bunu takip et" deriz; tracker sonraki her karede kutuyu kendisi çizer.

**Kare ve FPS nedir?** Video, art arda gösterilen fotoğraflardan oluşur; her birine kare denir. FPS, saniyedeki kare sayısıdır. 30 FPS'lik bir videoda tracker'ın her kare için yaklaşık 33 milisaniyesi vardır.

**Benchmark nedir?** Farklı tracker'ları aynı koşullarda sınava sokmaktır. Aynı sorular, aynı süre, aynı puanlama. Bu sınav üç soruyu yanıtlamalıdır:

1. Hedefi **ne kadar doğru** gösteriyor?
2. Hedefi **ne zaman kaybediyor**?
3. Kullanılacak cihazda **yeterince hızlı mı**?

**Doğru cevabı nereden biliyoruz?** Test videolarında hedefin gerçek yeri insanlar tarafından önceden işaretlenir. Buna **gerçek etiket** denir ve sınavın cevap anahtarıdır.

## 2. Neyi ölçüyoruz?

### Kutular ne kadar örtüşüyor? (IoU)

Çoğu ölçümün temeli budur. Tracker'ın kutusu ile gerçek kutu üst üste konur:

```text
IoU = iki kutunun ortak alanı / iki kutunun birlikte kapladığı toplam alan
```

- **1** → kutular birebir aynı
- **0** → kutular hiç değmiyor
- Örnek: aynı boyuttaki kutu genişliğinin %10'u kadar yana kayarsa IoU yaklaşık 0,82; yarısı kadar kayarsa yaklaşık 0,33 olur.

**Bu sayılar nereden geliyor?** Her iki kutunun alanına 100 diyelim. Tracker'ın kutusu genişliğinin %10'u kadar yana kayarsa:

- **Ortak alan:** Kutunun %10'u dışarı taşar, geriye 100 − 10 = **90** kalır.
- **Toplam alan:** İki kutunun alanı toplanır; ortak alan iki kez sayıldığı için bir kez çıkarılır: 100 + 100 − 90 = **110**.
- **IoU** = 90 / 110 ≈ **0,82**

Yarısı kadar kayarsa aynı hesapla ortak alan 50, toplam alan 100 + 100 − 50 = 150 olur: **IoU** = 50 / 150 ≈ **0,33**.

Yani IoU, kayma miktarından daha hızlı düşer: %50 kaymada puan 0,50 değil, 0,33'tür. Çünkü kayma hem ortak alanı küçültür hem toplam alanı büyütür.

### Kullanılacak ölçümler

| Ölçüm | Sade anlatımla | İyi olan |
|---|---|---|
| **Success AUC** (ana ölçüm) | Kutuların video boyunca genel örtüşme notu; ortalama IoU'ya çok yakındır | Yüksek |
| **Normalized Precision** | Kutunun merkezi hedefin merkezine ne kadar yakın? Hedefin büyüklüğü hesaba katılır | Yüksek |
| **SR@0.75** | Karelerin yüzde kaçında kutu hedefe sıkıca oturmuş (IoU > 0,75)? | Yüksek |
| **Kayıp oranı** | Videoların yüzde kaçında hedef tamamen kaybedildi? | Düşük |
| **Yeniden yakalama** | Hedef kaybolup geri geldiğinde bulunabildi mi, ne kadar sürede? | Sık ve hızlı |
| **TNR** | Hedef görüntüde yokken tracker "yok" diyebiliyor mu, yoksa başka bir şeyi mi gösteriyor? | Yüksek |
| **Gecikme** | Bir kareyi işlemek kaç milisaniye sürüyor? | Düşük |

### Success AUC nasıl hesaplanır?

IoU tek bir kareye puan verir. Success AUC ise bütün videoya tek bir not verir. Beş karelik bir videoda IoU değerleri şöyle olsun: **0,9 – 0,8 – 0,7 – 0,4 – 0,2**

**1. adım:** Farklı barajlar koyup her birini karelerin yüzde kaçının geçtiğine bakarız:

| Baraj (IoU eşiği) | Barajı geçen kareler | Başarı oranı |
|---|---|---|
| 0'dan büyük | 5 / 5 | %100 |
| 0,25'ten büyük | 4 / 5 | %80 |
| 0,50'den büyük | 3 / 5 | %60 |
| 0,75'ten büyük | 2 / 5 | %40 (bu, SR@0.75'tir) |
| 1'den büyük | 0 / 5 | %0 |

**2. adım:** Başarı oranlarının ortalamasını alırız: (100 + 80 + 60 + 40 + 0) / 5 = %56, yani **0,56**.

Baraj yükseldikçe başarı oranı düşer. Bu düşüş bir grafik olarak çizildiğinde eğrinin altında kalan alan Success AUC'dir (AUC: "eğri altındaki alan").

**Neden ortalama IoU'ya yakın?** IoU'su 0,7 olan bir kare, 0,7'ye kadar olan bütün barajları, yani barajların %70'ini geçer. Dolayısıyla her kare nota kendi IoU'su kadar katkı yapar. Örnekte ortalama IoU (0,9 + 0,8 + 0,7 + 0,4 + 0,2) / 5 = **0,60**'tır. Yukarıda 0,56 bulmamızın nedeni yalnızca 5 baraj kullanmamızdır; 101 baraj kullanılırsa sonuç 0,59 olur.

**SR@0.75'ten farkı ne?** SR@0.75 tek bir baraja, Success AUC bütün barajlara bakar. Bu yüzden notu aynı olan iki tracker farklı davranabilir:

| | 10 karedeki IoU değerleri | Ortalama IoU (≈ Success AUC) | SR@0.75 |
|---|---|---|---|
| **Tracker A** | 10 karede 0,60 | 0,60 | %0 |
| **Tracker B** | 6 karede 0,90; 4 karede 0,15 | 0,60 | %60 |

A hedefi hep izler ama kutusu hiç sıkı oturmaz. B çoğu karede çok iyidir, kalanlarda hedefi neredeyse kaçırır.

### Ölçümleri okurken

"Kayıp" herkes için aynı anlama gelmelidir. Örnek tanım: hedef görünürken art arda 10 karede IoU'nun 0,1'in altında kalması.

**Neden tek ölçüm yetmez?** Bir tracker hedefi hep biraz kayık gösterirken, diğeri videonun yarısında kusursuz çalışıp sonra hedefi tamamen kaybedebilir. İkisinin ortalama notu aynı çıkabilir, ama kullanımda çok farklı davranırlar.

**Neden ortalama hız yetmez?** 100 karenin 90'ı 10 ms, 10'u 100 ms sürsün. Ortalama 19 ms'dir ve iyi görünür; oysa her on kareden biri takılmaktadır. Bu yüzden **p95** değerine de bakılır: karelerin %95'i bu sürede veya daha kısa sürede işlenir. Bu örnekte p95 100 ms'dir ve sorunu gösterir.

## 3. Hangi videolarla test etmeli?

Kolay videolarda her tracker başarılı görünür. Sınavda şu zor durumlar da olmalıdır:

| Zorluk | Örnek |
|---|---|
| Örtüşme | Hedefin önüne ağaç veya başka biri geçiyor |
| Kadrajdan çıkma | Hedef görüntüden çıkıp geri geliyor |
| Benzer nesneler | Aynı renk ve modelde iki araç yan yana |
| Hızlı hareket | Hedef bulanık görünüyor |
| Boyut değişimi | Hedef kameraya yaklaşıyor veya uzaklaşıyor |
| Küçük hedef | Hedef görüntüde birkaç pikselden ibaret |
| Zor ışık | Gece, gölge veya karşıdan gelen güneş |
| Kamera hareketi | Kamera sallanıyor veya dönüyor |

Dikkat edilecekler:

- **Soruları önceden göstermeyin.** Tracker'ın geliştirilmesinde kullanılan videolar testte kullanılmamalı. Aynı videonun farklı kareleri de neredeyse aynı görüntüdür; videoyu ikiye bölmek yetmez, ayrı videolar kullanın.
- **Cevap anahtarı doğru olsun.** Hedefin bir kısmı gizliyken kutunun neyi kapsayacağı gibi kuralları yazılı hale getirin. Hedefin görünmediği kareleri de işaretleyin.
- **Kendi videolarınızı kullanın.** LaSOT ve GOT-10k gibi hazır video koleksiyonları başkalarının sonuçlarıyla karşılaştırma sağlar. Asıl kararı ise kendi kamera ve ortamınızdan gelen videolar vermelidir.

## 4. Sınavın kuralları

| Kural | Neden |
|---|---|
| Herkese aynı ilk kutuyu verin | Kimse avantajlı başlamasın |
| Başladıktan sonra yardım etmeyin | Gerçek kullanımda da düzelten biri olmayabilir |
| İlk kareyi puana katmayın | O karenin cevabını zaten siz verdiniz |
| Hedef görünürken cevap yoksa 0 puan verin | Zor karede susmak avantaj olmasın |
| Hedefin görünmediği kareleri TNR ile ayrı puanlayın | O karelerde doğru cevap "yok"tur |
| Önce her videonun notunu, sonra genel ortalamayı alın | Uzun bir video sonucu tek başına belirlemesin |
| Ayarları test videolarına bakarak değiştirmeyin | Bu, soruları görüp cevap ezberlemektir; ayar için ayrı videolar kullanın |

**Karşılaştırma noktası ekleyin.** Bir sonucun iyi olup olmadığı ancak kıyasla anlaşılır:

- **Sabit kutu:** İlk kutuyu hiç oynatmaz. Bu bile yüksek puan alıyorsa sınav fazla kolaydır.
- **Baseline (referans yöntem):** CSRT gibi bilinen, basit bir tracker. Yeni yöntem bunu geçemiyorsa ek karmaşıklığa değmez.

## 5. Gerçek hayata yakın testler

- **Kusurlu başlangıç:** Gerçekte ilk kutu tam yerinde çizilmez. Kutuyu bilerek %10 ve %20 kaydırıp sonucun ne kadar bozulduğuna bakın.
- **Gerçek zaman:** Canlı görüntü tracker'ı beklemez. Tracker yetişemediğinde aradaki kareleri atlayın; yavaşlığın doğruluğu ne kadar düşürdüğü ortaya çıkar.
- **Kötü görüntü:** Bulanıklık, düşük FPS, eksik kare ve düşük kaliteli video ile deneyin.
- **Doğru cihaz:** Hızı, sistemin gerçekten çalışacağı cihazda ölçün. Güçlü bir bilgisayardaki sonuç küçük bir cihaz için geçerli değildir. Program ilk açıldığında yavaş olabileceği için ilk ölçümleri saymayın.

## 6. Sonuçları nasıl sunmalı?

| Yöntem | Success AUC ↑ | Norm. Prec. ↑ | SR@0.75 ↑ | Kayıp oranı ↓ | p95 gecikme (ms) ↓ | Bellek ↓ |
|---|---|---|---|---|---|---|
| Sabit kutu | | | | | | |
| Baseline | | | | | | |
| Yeni yöntem | | | | | | |

↑ yüksek olan iyi, ↓ düşük olan iyi.

- **Sonuçları zorluk türüne göre de gösterin.** Genel notu iyi olan bir tracker gece görüntüsünde tamamen başarısız olabilir.
- **En kötü videoları izleyin.** Hatanın nedenini sayılardan daha iyi anlatırlar.
- **Küçük farklara hemen güvenmeyin.** Az sayıda videoda 1 puanlık fark şans eseri olabilir. Sonucu, farkın ne kadar kesin olduğunu gösteren **güven aralığıyla** verin ve bunu kare değil video sayısına göre hesaplayın.
- **Koşulları kaydedin.** Yazılım sürümü, cihaz ve ayarlar yazılı olmalı ki test aynı şekilde tekrarlanabilsin.

**Nasıl karar verilir?**

1. Testten önce olmazsa olmazları belirleyin. Örnek: 30 FPS canlı video için p95 gecikme 33 ms'nin altında olmalı.
2. Bu şartları sağlamayanları eleyin.
3. Kalanları Success AUC ve kayıp oranına göre sıralayın.

## Mini sözlük

| Terim | Anlamı |
|---|---|
| **Tracker** | Hedefi video boyunca izleyen yazılım |
| **Kutu (bounding box)** | Hedefin yerini gösteren dikdörtgen |
| **Gerçek etiket (ground truth)** | İnsanların işaretlediği doğru konum; cevap anahtarı |
| **IoU** | İki kutunun örtüşme oranı, 0 ile 1 arası |
| **FPS** | Saniyedeki kare sayısı |
| **Gecikme** | Bir karenin işlenme süresi |
| **p95** | Karelerin %95'inin altında veya eşit kaldığı süre |
| **Baseline** | Karşılaştırma için kullanılan referans yöntem |
| **SOT** | Single Object Tracking, tekli nesne takibi |
