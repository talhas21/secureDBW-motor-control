# SecureDBW MN82 – Arduino Nano kodu

İki ayrı sketch var. İkisi de eski dosyalardan bağımsız çalışır.

| Klasör | Ne işe yarar |
|---|---|
| `imu_kalibrasyon/` | MPU6050'nin 6 yüzey kalibrasyonu ve ileri ekseni bulma. **Bir kez** çalıştırılır, çıktısı `config.h`'e yapıştırılır. |
| `arac_ana/` | Asıl araç kodu: sabit hız (PI), durma, direksiyon, bump testi, IMU + Kalman, canlı telemetri. |

Her klasörü olduğu gibi Arduino sketch klasörüne kopyalayın. `arac_ana.ino`'yu açınca diğer dosyalar sekme olarak görünür.
Kart ayarı: **Arduino Nano, ATmega328P (Old Bootloader)**.

## arac_ana dosyaları

| Dosya | İçerik |
|---|---|
| `arac_ana.ino` | Ana dosya: setup, loop zamanlaması (IMU 100 Hz, kontrol 20 Hz, telemetri 20 Hz), komutlar |
| `config.h` | **Bütün ayarlar**: pinler, kalibrasyon sabitleri, PI, Kalman, direksiyon tablosu |
| `motor.*` | BTS7960 sürücü |
| `direksiyon.*` | Servo, tekerlek açısı → servo µs tablosu |
| `enkoder.*` | TCRT5000 darbe sayacı, milin tam turu üzerinden hız |
| `imu.*` | MPU6050 okuma, durgun kalibrasyon, yerçekimini çıkarma, durgunluk (ZUPT) tespiti |
| `kalman.*` | 2 durumlu Kalman: x = [v, b] (hız, ivme bias'ı) |
| `hiz_kontrol.*` | PI (anti-windup, rampa, ileri besleme), elle PWM, bump testi, sensör arıza koruması |
| `telemetri.*` | CSV satırı ve `#` durum mesajları |

## Kalibrasyon sırası

1. `imu_kalibrasyon` yükle, PuTTY (115200) ile adımları izle:
   - durgun ölçüm (5 sn),
   - aracı 6 farklı yüzeyine koy (sıra önemli değil, kod yüzeyi kendisi bulur),
   - aracı elle ileri it (ileri ekseni ve işareti bulunur).
2. Çıkan 4 satırı (`ACC_OFS`, `ACC_OLC`, `IMU_ILERI_EKSEN`, `IMU_ILERI_ISARET`) `arac_ana/config.h`'e yapıştır.
3. `v` + Enter ile doğrula: araç hangi yöne çevrilirse çevrilsin `|a|` ≈ 1.000 g olmalı.
4. `arac_ana` yükle. Açılışta 3 sn **kıpırdatmayın**: jiroskop bias'ı ve yerçekimi yönü ölçülür. Sonradan `k` ile tekrarlanır.

Neden 6 yüzey gerekli: durgun ölçüm tek başına "sensörün sıfır hatası" ile "araç eğik duruyor"u ayırt edemez. 6 yüzey kalibrasyonu sıfır hatasını ve ölçek hatasını ayrı ayrı bulur.

## Komutlar

Harfler tek başına gider. Sayılar Enter ile biter; Enter yerine `;` da kullanılabilir.

| Komut | Etki |
|---|---|
| `h0.3;` | 0.3 m/s sabit hız (PI). `h0;`, `x` veya boşluk: dur |
| `w` / `s` | elle PWM +10 / −10 (PI kapanır) |
| `u` | bump testi: PWM 60 → 80 → 60 (açık çevrim, FOPDT için) |
| `r` | yön değiştir (sadece dururken) |
| `10;` | direksiyon 10° sağa (`-10;` sola). `a`/`d`: −1/+1°. `c`: orta |
| `q` / `e` | servo ham −10 / +10 µs (direksiyon tablosunu ölçmek için) |
| `k` | IMU durgun kalibrasyonu (dururken) |
| `f` | PI'nin kullandığı hız: enkoder ↔ Kalman |
| `n` | darbe sayacını sıfırla |
| `m` | işaret: `isaret` kanalı 1 artar (rahatsızlığı uyguladığınız anı işaretlemek için) |
| `p` | CSV akışını aç/kapa |
| `?` | yardım |

## CSV kanalları (sırasıyla)

| # | Ad | Açıklama |
|---|---|---|
| 1 | t_ms | zaman (ms) |
| 2 | mod | 0 boş, 1 elle, 2 PI, 3 bump |
| 3 | hedef | hedef hız (m/s) |
| 4 | v_ref | rampalı referans (m/s) |
| 5 | pwm | motor PWM |
| 6 | yon | +1 ileri, −1 geri |
| 7 | aci | direksiyon (derece) |
| 8 | darbe | toplam darbe |
| 9 | v_ham | enkoder hızı, filtresiz |
| 10 | v_enc | enkoder hızı, filtreli |
| 11 | v_kf | Kalman hızı |
| 12 | b_kf | Kalman'ın tahmin ettiği ivme bias'ı (m/s²) |
| 13 | a_ileri | yerçekimi çıkarılmış ileri ivme (m/s²) |
| 14 | v_imu | sadece ivme entegrali (kaymayı göstermek için) |
| 15 | yaw_hizi | dikey eksende dönüş hızı (°/s), sola + |
| 16 | egim | burun yukarı eğim (°) |
| 17 | duruyor | ZUPT: IMU sakin ve darbe yok (0/1) |
| 18 | kaynak | PI hız kaynağı: 0 enkoder, 1 Kalman |
| 19 | isaret | `m` sayacı |

## SerialPlot ile canlı çizim ve kayıt

İndirme: https://github.com/hyOzd/serialplot/releases (Windows kurulum dosyası).

**COM portunu aynı anda tek program açabilir.** SerialPlot açıkken PuTTY ve Arduino Serial Monitor kapalı olmalı. Kod yüklerken de SerialPlot'ta portu kapatın.

1. **Port** sekmesi: COM3 (sizinki), 115200 → **Open**.
2. **Data Format** sekmesi: **ASCII**, ayırıcı **virgül (,)**, kanal sayısı **19**.
3. **Plot** sekmesi:
   - Kanal isimlerini yukarıdaki tablodaki sırayla girin.
   - Gerekmeyenlerin kutusunu kaldırın (t_ms, darbe, isaret...).
   - Araç çubuğundaki **Multi Plot** her kanalı ayrı grafikte gösterir.
   - Önerilen görünüm: hedef + v_enc + v_kf aynı grafikte, pwm ayrı, a_ileri + b_kf ayrı.
4. **Commands** sekmesi: buton tanımlayın (ASCII). Örnekler: `h0.3;`, `h0.5;`, `x`, `u`, `k`, `f`, `m`.
5. **Record** sekmesi: dosya adı seçin → **Record**. Bütün kanallar CSV'ye yazılır; Python ile analiz için bunu kullanın.

X ekseni örnek sayısıdır: 20 örnek = 1 saniye. Buffer'ı 1000 yaparsanız son 50 saniye görünür.
`#` ile başlayan mesaj satırları SerialPlot'ta sorun çıkarırsa `config.h`'te `MESAJ_YAZ = false` yapın.

## Kalman ayarı

Model (ayrık zaman kinematik):

- Tahmin: `v[k+1] = v[k] + dt·(a[k] − b[k])`, `b[k+1] = b[k]`
- Ölçüm: enkoder hızı `z = v + gürültü`
- Durgunken ölçüm: `z = 0` (ZUPT)

Parametreler (`config.h`):

- `KF_SIGMA_A`: ivme gürültüsü. Kalibrasyon sketch'i durgun değeri verir; sürüş titreşimi için onun 5–10 katını alın.
- `KF_SIGMA_B`: bias'ın değişim hızı. Rampada eğim de bias gibi göründüğü için çok küçük seçmeyin.
- `KF_R_ENC`: sabit hızda `v_ham`'ın varyansı.
- `KF_R_ZUPT`: durgunken "hız = 0" ölçümüne güven.

Kontrol: sabit hızda `v_kf`, `v_enc`'ten daha düzgün ama ona yakın olmalı. `b_kf` yavaş değişmeli. `v_imu` ise zamanla kayar; bu, entegrasyon hatasının neden düzeltilmesi gerektiğini gösterir.
