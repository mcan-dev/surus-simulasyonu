# Sürüş Simülasyonu (C++ / raylib)

C++ ve [raylib](https://www.raylib.com/) ile sıfırdan yazılmış küçük bir 3B sürüş simülasyonu. Amaç oyun yapmak değil; oyun motoru tekniklerini kullanarak araç fiziği, çarpışma, trafik ve veri kaydı gibi simülasyon kavramlarını adım adım öğrenmek.

![Ekran görüntüsü](docs/ekran_goruntusu.png)

## Özellikler

- **Araç fiziği:** bisiklet modeli (dönme hızı = v / L · tan δ), hıza bağlı direksiyon sınırı (yanal ivme), sürtünme, yol dışında yavaşlama
- **Klavye için yumuşak direksiyon:** sanal direksiyon simidi rampası, kendiliğinden ortalama, ayarlanabilir hassasiyet
- **Pist ve yarış:** kapalı pist, kontrol kapıları, tur süresi ve en iyi tur
- **Trafik:** iki yönlü 10 araç, öndeki araca göre yavaşlayan basit yapay zekâ
- **Çarpışma:** ağaçlar, kapı direkleri ve trafik araçları; araçlar arasında momentum korunumuna dayalı çarpışma (itme / impulse)
- **Hasar:** darbe hızının karesiyle artan hasar, çeken direksiyon, düşen azami hız, duman, kıvılcım, kamera sarsıntısı ve çarpma sesi (kodla üretilir)
- **Tekerlekler:** modelin teker parçaları ayrı çizilir; ön tekerler direksiyonla döner, hepsi hıza göre yuvarlanır
- **Motor ve vites:** 5 ileri + geri otomatik vites, hızdan hesaplanan devir, debriyaj kayması
- **Ses sentezi:** motor, lastik, yol ve rüzgâr sesi dosyadan değil, fiziğe göre gerçek zamanlı üretilir: silindir patlamaları, egzoz rezonansı (filtreler), gaz kesince egzoz patlamaları, yapış-kay lastik cıyaklaması (ayrı ses iş parçacığı, `std::atomic`)
- **Lastik izleri ve fren lambaları:** sert frende ya da limitte dönerken yerde iz kalır, lastik cıyaklar
- **Kameralar:** takip, kokpit (hız ve devir göstergeli 2B panel) ve kuşbakışı
- **Mini harita** ve **telemetri:** son 10 saniyenin hız / direksiyon grafiği, CSV olarak veri kaydı

## Kontroller

| Tuş | İşlev |
| --- | --- |
| W / S (↑ / ↓) | Gaz / fren-geri |
| A / D (← / →) | Direksiyon |
| 1 / 2 | Direksiyon hassasiyetini azalt / artır |
| C | Kamera değiştir (takip → kokpit → kuşbakışı) |
| G | Telemetri grafiğini aç / kapat |
| L | Veri kaydını başlat / durdur (`resources/surus_kaydi_N.csv`) |
| M | Sesi aç / kapat |
| T | Araba modelini 180° çevir |
| R | Başa dön ve aracı tamir et |

## Derleme (Windows, Visual Studio)

1. Depoyu indir: `git clone <depo-adresi>`
2. Klasördeki `build-VisualStudio2022.bat` dosyasını çalıştır. İlk çalıştırmada raylib'i GitHub'dan kendisi indirir ve `.sln` dosyasını oluşturur.
3. Oluşan `.sln` dosyasını Visual Studio ile aç, **Ctrl+F5** ile çalıştır.

`src` klasörüne yeni bir `.cpp` / `.h` eklersen 2. adımı tekrarla.

Proje [raylib-quickstart](https://github.com/raylib-extras/raylib-quickstart) şablonunu kullanır; MinGW ve diğer platformlar için şablonun kendi talimatları `docs/raylib-quickstart-README.md` dosyasında.

## Dosya yapısı

```
src/
  main.cpp        ana döngü: girdi -> güncelleme -> çizim
  ortak.h         sabitler ve küçük yardımcılar
  arac.h/.cpp     araç fiziği, direksiyon, hasar
  dunya.h/.cpp    pist, ağaçlar, engeller, çarpışma testi, tur kuralları
  trafik.h/.cpp   trafik araçları, yapay zekâ, araç-araç çarpışması
  efektler.h/.cpp kıvılcım, duman, lastik izleri, çarpma sesi
  motor.h/.cpp    otomatik vites kutusu ve motor devri
  ses.h/.cpp      motor ve lastik sesi sentezi
  telemetri.h/.cpp ölçüm, grafik, CSV kaydı
  cizim.h/.cpp    3B sahne, kamera, gösterge paneli, mini harita
resources/        araba modeli ve dokusu
docs/             ekran görüntüsü, şablon belgeleri
```

Model (fizik, kurallar) ile görüntü (çizim) ayrı dosyalarda tutulur: `arac`, `dunya`, `trafik`, `motor` ve `telemetri` hiçbir şey çizmez; `cizim` hiçbir durumu değiştirmez.

## Ayarlanabilir parametreler

| Parametre | Dosya | Etkisi |
| --- | --- | --- |
| `YANAL_IVME` | `arac.cpp` | Yüksek hızda ne kadar dönülebildiği (gerçekçi: 9, şu an: 27) |
| `DONUS_HIZI`, `MERKEZE_DONUS` | `arac.cpp` | Direksiyonun tepki ve ortalanma hızı |
| `VITES_ORANI`, `YUKARI_DEVIR` | `motor.cpp` | Vites oranları, vites atma devri |
| `ESNEKLIK` | `trafik.cpp` | Çarpışmada sekme (0: yapışır, 1: tam seker) |
| `MAX_HIZ`, `YOL_GENISLIGI` | `ortak.h` | Azami hız, yol genişliği |

## Telemetri verisi

`L` ile kaydedilen CSV dosyasında saniyede 10 satır bulunur:
`zaman_s, x_m, z_m, hiz_kmsa, simit, teker_aci_derece, gaz, devir_rpm, vites, hasar_yuzde, yolda`

Ondalık ayırıcı noktadır; Türkçe Excel'de **Veri → Metinden/CSV'den** ile açıp ayırıcıyı nokta seç.

## Kaynaklar ve lisanslar

- [raylib](https://github.com/raysan5/raylib), Ramon Santamaria, zlib lisansı
- [raylib-quickstart](https://github.com/raylib-extras/raylib-quickstart) şablonu, Jeffery Myers, CC0 1.0
- Araba modeli (`resources/araba.glb`, `resources/Textures/colormap.png`): [Kenney Car Kit](https://kenney.nl/assets/car-kit), Kenney, CC0 1.0

## Yazar

Mustafacan Ünal
