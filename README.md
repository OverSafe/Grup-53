# Üretici-Tüketici Sistemi ve Kilitlenme Tespiti

Sakarya Üniversitesi, İşletim Sistemleri dersi dönem projesi (2026-2027 Güz)

**Grup 53**

| Öğrenci No | Ad Soyad | GitHub |
|---|---|---|
| B231210102 | Uğur Akkuş | [ugurakkus24](https://github.com/ugurakkus24) |
| B241210024 | Muhammed İpek | [Muho06](https://github.com/Muho06) |
| B241210008 | Ayberk Günal | [OverSafe](https://github.com/OverSafe) |

## Çalıştırma

Windows ve MinGW gerekir. `C:\MinGW\bin` klasörü PATH'e ekli olmalıdır.
Proje klasöründe komut istemi veya PowerShell açılıp şunlar yazılır:

```
mingw32-make                               derler
mingw32-make run                           örnek yapılandırma (20 sn), olaylar ekrana yazılır
.\pc_sim.exe configs\deney3.conf log.txt   olaylar log.txt'ye, kilitlenmeler ve özet ekrana
mingw32-make deneyler                      bütün deneyler (yaklaşık 6 dk), çıktılar cikti\ klasörüne
mingw32-make clean                         derlenen dosyayı siler
```

## Dosyalar

| Dosya | Görevi |
|---|---|
| `src/main.c` | İş parçacıklarını başlatır, süre dolunca durdurur |
| `src/config.c` | Yapılandırma dosyasını okur |
| `src/buffer.c` | Sınırlı tampon: `empty`, `full` ve `mutex` semaforları |
| `src/producer.c`, `src/consumer.c` | Üretici ve tüketici iş parçacıkları |
| `src/deadlock.c` | Bekleme grafı ile kilitlenme tespiti ve kurban seçimi |
| `src/metrics.c` | Çalışma sonundaki ölçümler |
| `src/common/utils.c` | Zaman ve log |
| `configs/` | Örnek ve deney yapılandırmaları |
| `cikti/` | Programın terminal çıktıları |
| `docs/REPORT.pdf` | Teknik rapor |

## Yapılandırma

```
A[22]      // A tamponunun boyutu
t:20       // çalışma süresi (sn)
P1>A       // P1 üreticisi A'ya yazar
A>C1       // C1 tüketicisi A'dan okur
B>C3>A     // C3, B'den okur ve A'ya yazar
P1:2       // P1 her 2 ms'de bir üretir
```

Önce tamponlar, sonra bağlantılar, en son süreler yazılmalıdır. Deney 3'te ayrıca
`mod:guvensiz` satırı vardır: aktarıcılar iki kilidi iç içe alır ve kilitlenme oluşur.
