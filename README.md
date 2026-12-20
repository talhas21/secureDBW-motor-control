# SecureDBW MN82 – Arduino Nano Motor ve Sürüş Kontrolü

MN82 şasisi için geliştirilmiş Arduino Nano tabanlı motor, direksiyon, IMU + Kalman filtresi ve telemetri kodları. Repoda iki farklı sürüş sürümü, tek seferlik IMU kalibrasyon aracı ve eski kontrolcüye ait test kayıtları yer alır.

## Klasör Yapısı (Nerede Ne Var?)

| Klasör | İçerik ve Amaç |
|---|---|
| `arac_joystick/` | **Joystick ile sürüş versiyonu.** HW-504 analog joystick ile bilgisayardan bağımsız (veya PC bağlıyken canlı telemetri ile) sürüş sağlar: sabit hız (PI + ileri besleme), keskin/yumuşak fren, direksiyon, geri vites, kablo kopma koruması ve LED durum göstergesi. |
| `arac_ana/` | **Kablo (USB / seri port) ile sürüş versiyonu.** Bilgisayara kablo ile bağlıyken seri komutlarla sürülür; sabit hız (PI), elle PWM, direksiyon ve ham servo µs ayarı, açık çevrim bump testi, IMU + Kalman ve canlı telemetri içerir. |
| `imu_kalibrasyon/` | **Tek seferlik MPU6050 kalibrasyon sketch'i.** Durgun gürültü ölçümü, 6 yüzey ivmeölçer kalibrasyonu ve ileri eksen tespiti yapar. Çıktısı `arac_joystick/config.h` ve `arac_ana/config.h` içine yapıştırılır. |
| `test_sonuclari_eski_kontrolcu/` | Eski kontrolcü ile alınmış açık çevrim bump testi ve sabit hız CSV kayıtları ile hazır SerialPlot görünüm dosyası (`test_ayar_plot.ini`). |

> **Arduino IDE kurulumu:** Kullanmak istediğiniz sketch klasörünü (`arac_joystick`, `arac_ana` veya `imu_kalibrasyon`) doğrudan Arduino IDE ile açın; ana `.ino` dosyası açıldığında klasördeki diğer modüller sekme olarak otomatik yüklenir.  
> **Kart ayarı:** `Arduino Nano`, işlemci `ATmega328P (Old Bootloader)`.

---

## Donanım ve Pin Bağlantıları

Tüm pin tanımları ve sürüş parametreleri ilgili klasördeki `config.h` dosyasında toplanmıştır.

| Bileşen | Arduino Nano Pinleri | Kullanıldığı Sürüm |
|---|---|---|
| Motor Sürücü (BTS7960) | `RPWM → D5`, `LPWM → D6`, `R_EN → D7`, `L_EN → D8` | `arac_joystick`, `arac_ana` |
| Direksiyon Servosu | `Sinyal → D9` | `arac_joystick`, `arac_ana` |
| Hız Sensörü (TCRT5000 DO) | `DO → D2` | `arac_joystick`, `arac_ana` |
| IMU (MPU6050, I2C `0x68`) | `SDA → A4`, `SCL → A5`, `VCC → 5V`, `GND` | Tümü |
| Joystick (HW-504) | `VRx → A2`, `VRy → A3`, `SW → D4`, `+5V`, `GND` | `arac_joystick` |
| Durum LED'i | `D13` (dahili LED) | `arac_joystick` |

---

## Kod Modülleri

`arac_joystick/` ve `arac_ana/` aynı modüler mimariyi paylaşır; joystick sürümünde ek olarak `joystick.*` modülü ve fren/kalkış iyileştirmeleri bulunur.

| Dosya | Sorumluluk |
|---|---|
| `arac_joystick.ino` / `arac_ana.ino` | Ana döngü, görev zamanlaması (IMU + Kalman tahmin, hız kontrolü, telemetri) ve seri komut işleyici |
| `config.h` | Pinler, sürüş parametreleri, direksiyon tablosu, PI/ileri besleme katsayıları, IMU kalibrasyonu ve Kalman ayarları |
| `joystick.h/.cpp` *(sadece `arac_joystick`)* | Analog joystick okuma, açılış orta noktası ölçümü, ölü bölge, buton debounce, kablo kopma koruması ve başlangıç güvenlik kilidi |
| `motor.h/.cpp` | BTS7960 motor sürücü kontrolü (ileri/geri, dinamik fren ve serbest bırakma) |
| `direksiyon.h/.cpp` | Tekerlek açısı → servo darbe genişliği (µs) tablosu ve servo kontrolü |
| `enkoder.h/.cpp` | TCRT5000 darbe sayımı ve milin tam turu üzerinden filtrelenmiş hız hesabı |
| `imu.h/.cpp` | MPU6050 okuma, açılış durgun kalibrasyonu, yerçekimi bileşenini çıkarma, eğim/yaw hesabı ve durgunluk (ZUPT) tespiti |
| `kalman.h/.cpp` | 2 durumlu Kalman filtresi (`x = [v, b]`: hız ve ivme bias'ı) |
| `hiz_kontrol.h/.cpp` | PI hız kontrolcüsü (anti-windup, rampa, ileri besleme, sensör arıza koruması; `arac_joystick`'te ayrıca viraj sürtünmesi telafisi, kalkış ön yüklemesi ve keskin/yumuşak fren) |
| `telemetri.h/.cpp` | CSV telemetri satırları ve `#` önekli durum mesajları |

---

## 1. Joystick ile Sürüş (`arac_joystick/`)

Araç bilgisayara bağlı olmadan da doğrudan pille sürülebilir; USB bağlandığında aynı anda seri telemetri ve acil/ayar komutları da çalışır.

### Açılış ve Güvenlik
- Güç verildiğinde açılış kalibrasyonu boyunca araca ve joystick çubuğuna dokunmayın (IMU durgun kalibrasyonu ve joystick orta noktası ölçülür).
- Güvenlik kilidi gereği joystick çubuğu ortada sabit kalmadan sürüş aktif olmaz.
- İsteğe bağlı kablo kopma koruması `config.h` içindeki `KORUMA_SEVIYE` ayarı ile açılabilir.

### Joystick Kontrolleri
- **İleri it:** Sabit hız moduna (`V_SABIT`) geçer. Çubuk ortaya bırakıldığında araç bu hızı korur.
- **Aşağı çek:** Fren uygular (`FREN_KESKIN = true` ise motor hemen kısa devre dinamik frene alınır; `false` ise rampalı yumuşak fren yapılır).
- **Sağ / Sol:** Çubuğun itilme miktarına orantılı direksiyon açısı verir.
- **Buton (SW):** Sadece araç tamamen dururken ileri / geri yön değiştirir (geri viteste `V_GERI` kullanılır).

### LED (`D13`) Durum Göstergesi

| LED Davranışı | Anlamı |
|---|---|
| Sabit yanık (açılışta) | IMU ve joystick kalibrasyonu sürüyor (dokunmayın) |
| Yavaş yanıp sönme | Joystick hazır değil (çubuğu ortada bırakın) |
| Sönük | Araç duruyor, sürüşe hazır |
| Sabit yanık (sürüşte) | Sabit hız (PI) aktif |
| Orta hızda yanıp sönme | Fren modu aktif |
| Hızlı yanıp sönme | Arıza (joystick kablosu veya hız sensörü) |

### Seri Port Komutları (`arac_joystick/`, `115200` baud)

| Komut | Etki |
|---|---|
| `x` veya boşluk | Acil dur |
| `h0.4;` | Joystick ileri sabit hızını (`vSabit`) çalışma anında günceller (ör. 0.4 m/s) |
| `k` | IMU durgun kalibrasyonu (sadece dururken) |
| `f` | PI hız kaynağını değiştirir: enkoder ↔ Kalman |
| `n` | Enkoder darbe sayacını sıfırlar |
| `m` | İşaret sayacını (`isaret`) 1 artırır |
| `p` | CSV telemetri akışını açar / kapatır |
| `?` | Kısa yardım mesajını yazdırır |

---

## 2. Kablo ile Sürüş ve Test (`arac_ana/`)

Bilgisayara USB kablosu ile bağlıyken seri terminal (PuTTY, Arduino Serial Monitor) veya SerialPlot üzerinden sürüş, direksiyon tablosu kalibrasyonu ve sistem tanılama (bump testi) yapmak için kullanılır.

Harf komutları tek başına çalışır; sayısal değerler `Enter` veya `;` ile sonlandırılır (SerialPlot butonları için `;` uygundur).

| Komut | Etki |
|---|---|
| `h0.3;` | Belirtilen sabit hızda (ör. 0.3 m/s) PI sürüşü başlatır. `h0;`, `x` veya boşluk durdurur |
| `w` / `s` | Elle PWM artır / azalt (PI kapanır) |
| `u` | Açık çevrim bump testi başlatır (FOPDT / ileri besleme haritası çıkarımı için) |
| `r` | İleri / geri yön değiştirir (sadece dururken) |
| `10;` / `-10;` | Direksiyonu doğrudan derece cinsinden çevirir (+ sağ, − sol) |
| `a` / `d` / `c` | Direksiyonu adım adım sola / sağa çevirir veya ortalar |
| `q` / `e` | Servo sinyalini ham olarak µs cinsinden azaltır / artırır (direksiyon tablosu ölçümü için) |
| `k` | IMU durgun kalibrasyonu (sadece dururken) |
| `f` | PI hız kaynağını değiştirir: enkoder ↔ Kalman |
| `n` | Enkoder darbe sayacını sıfırlar |
| `m` | İşaret sayacını (`isaret`) 1 artırır |
| `p` | CSV telemetri akışını açar / kapatır |
| `?` | Kısa yardım mesajını yazdırır |

---

## 3. IMU Kalibrasyonu (`imu_kalibrasyon/`)

Durgun ölçüm tek başına sensörün sıfır hatasını aracın eğiminden ayırt edemez; bu nedenle eksen ofset ve ölçek hatalarını ayırmak için 6 yüzey kalibrasyonu yapılır.

1. `imu_kalibrasyon/imu_kalibrasyon.ino` dosyasını karta yükleyin ve seri terminali `115200` baud (Newline / Enter) ile açın.
2. Ekrandaki yönlendirmeleri izleyin:
   - Durgun ölçüm aşamasında aracı kıpırdatmadan bekleyin.
   - Aracı 6 farklı yüzeyi üzerine yerleştirip her yüzeyde onaylayın (sıra önemli değildir, eksen otomatik algılanır).
   - Aracı normal konumuna koyup yönlendirme geldiğinde elle ileri doğru kısa ve net şekilde itin.
3. Çıktıdaki `ACC_OFS`, `ACC_OLC`, `IMU_ILERI_EKSEN` ve `IMU_ILERI_ISARET` satırlarını kullanacağınız sketch'in (`arac_joystick/config.h` ve/veya `arac_ana/config.h`) içine yapıştırın.
4. `v` + Enter ile doğrulama yapın; araç hangi yöne çevrilirse çevrilsin toplam ivme büyüklüğü `|a| ≈ 1.000 g` civarında olmalıdır.
5. Asıl araç kodunu yükledikten sonra her açılışta araç durgun kalibrasyon yapar; istenirse dururken `k` komutuyla tekrarlanabilir.

---

## 4. Telemetri (CSV) ve SerialPlot

Her iki sürüş sketch'i de seri porttan `115200` baud hızında virgülle ayrılmış CSV satırları yayınlar.

| # | Kanal | Açıklama |
|---|---|---|
| 1 | `t_ms` | Zaman damgası (ms) |
| 2 | `mod` | Kontrol modu: `0` boş, `1` elle PWM, `2` PI, `3` bump, `4` fren *(sadece `arac_joystick`)* |
| 3 | `hedef` | Hedef hız (m/s) |
| 4 | `v_ref` | Rampalı referans hız (m/s) |
| 5 | `pwm` | Motor PWM çıkışı |
| 6 | `yon` | Sürüş yönü (`+1` ileri, `−1` geri) |
| 7 | `aci` | Direksiyon açısı (derece) |
| 8 | `darbe` | Toplam enkoder darbesi |
| 9 | `v_ham` | Filtresiz enkoder hızı (m/s) |
| 10 | `v_enc` | Filtreli enkoder hızı (m/s) |
| 11 | `v_kf` | Kalman filtresi hız tahmini (m/s) |
| 12 | `b_kf` | Kalman ivme bias tahmini (m/s²) |
| 13 | `a_ileri` | Yerçekimi çıkarılmış ileri ivme (m/s²) |
| 14 | `v_imu` | Sadece ivme entegrali ile hız (kaymayı gözlemlemek için) |
| 15 | `yaw_hizi` | Dikey eksen dönüş hızı (°/s, sola +) |
| 16 | `egim` | Burun yukarı eğim açısı (°) |
| 17 | `duruyor` | ZUPT bayrağı: IMU sakin ve enkoder darbesi yok (`0` / `1`) |
| 18 | `kaynak` | PI hız kaynağı: `0` enkoder, `1` Kalman |
| 19 | `isaret` | `m` komutu ile artırılan olay işareti |

### SerialPlot Kullanımı
- **İndirme:** https://github.com/hyOzd/serialplot/releases
- COM portunu aynı anda tek program kullanabilir; SerialPlot açıkken Arduino Serial Monitor ve PuTTY kapalı olmalı, kod yüklerken port kapatılmalıdır.
- Hazır kanal ve filtre ayarlarını kullanmak için `test_sonuclari_eski_kontrolcu/test_ayar_plot.ini` dosyasını SerialPlot'a yükleyip yalnızca kendi COM portunuzu seçmeniz yeterlidir.
- Manuel kurulumda format olarak **ASCII**, ayırıcı **virgül (`,`)**, `#` önekli satırlar hariç tutulacak şekilde ayarlayın (gerekirse `config.h` içinde `MESAJ_YAZ = false` yapılabilir).
- **Commands** sekmesinden sık kullanılan seri komutlar (`h0.3;`, `x`, `u`, `k`, `f`, `m`) için butonlar tanımlanabilir; **Record** sekmesi tüm kanalları analiz için CSV olarak kaydeder.

---

## 5. Eski Kontrolcü Test Kayıtları (`test_sonuclari_eski_kontrolcu/`)

İlk kablolu kontrolcü ayarları ile alınmış ham telemetri kayıtları ve grafik yapılandırması bu klasörde saklanır:

| Dosya | İçerik |
|---|---|
| `test_ayar_plot.ini` | SerialPlot için hazır kanal, renk ve `#` yorum filtresi ayarları |
| `test_h03_bump608060kisa` | Kısa açık çevrim bump testi (PWM 60 → 80 → 60) |
| `test_h03_bump6012060` | Açık çevrim bump testi (PWM 60 → 120 → 60) |
| `test_h03_bump6025560` | Yüksek basamaklı bump testi (PWM 60 → 255 → 60) |
| `test_h03_bump6025560v2` | Yüksek basamaklı bump testi 2. tekrar |
| `test_h03_fbasmadik` | 0.3 m/s sabit hız sürüş kaydı (varsayılan hız kaynağı ile) |
| `test_h03_fbastik` | 0.3 m/s sabit hız sürüş kaydı (`f` ile hız kaynağı değiştirilerek) |

---

## 6. Kalman Filtresi Notları

Ayrık zaman kinematik modeli hız (`v`) ve ivmeölçer bias'ını (`b`) birlikte kestirir:

- **Tahmin:** `v[k+1] = v[k] + dt · (a[k] − b[k])`, `b[k+1] = b[k]`
- **Ölçüm güncellemesi:** Enkoderden taze hız geldiğinde `z = v_ham`; araç durgunken (ZUPT) `z = 0`.
- **Güvenlik:** Kalman tahmini enkoder hızından uzun süre belirgin biçimde saparsa (ör. tekerlek havadayken veya IMU bağlantısı bozulduğunda) kontrolcü otomatik olarak enkoder hızına geçer (`f` ile tekrar Kalman'a dönülebilir).

Ayar parametreleri `config.h` içinde yer alır:
- `KF_SIGMA_A`: Sürüş titreşimi dahil ivme gürültüsü.
- `KF_SIGMA_B`: İvme bias'ının zamanla değişim hızı (eğim değişimleri bias olarak görüldüğü için çok küçük seçilmemelidir).
- `KF_R_ENC`: Enkoder hızı ölçüm varyansı.
- `KF_R_ZUPT`: Durgun halde sıfır hız ölçümüne duyulan güven.
