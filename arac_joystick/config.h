// config.h - arac_joystick: TUM ayarlar burada. Diger dosyalara dokunmadan buradan degistirin.
#pragma once
#include <Arduino.h>

// ================= PINLER =================
// BTS7960: RPWM D5, LPWM D6, R_EN D7, L_EN D8 | Servo D9 | Hiz sensoru (TCRT5000 DO) D2
// MPU6050: SDA A4, SCL A5, VCC 5V, GND | Joystick (HW-504): VRx A2, VRy A3, SW D4, +5V, GND | LED D13
const uint8_t PIN_RPWM = 5, PIN_LPWM = 6, PIN_R_EN = 7, PIN_L_EN = 8;
const uint8_t PIN_SERVO = 9, PIN_ENKODER = 2;
const uint8_t PIN_JOY_X = A2, PIN_JOY_Y = A3, PIN_JOY_SW = 4, PIN_LED = 13;

// ================= JOYSTICK SURUS =================
const float V_SABIT = 0.45;                 // ileri itince gidilen sabit hiz (m/s). Seri: h0.4; ile degisir
const float V_GERI  = 0.2;                  // geri viteste sabit hiz (m/s)
const bool  FREN_KESKIN = true;             // true: asagi cekince motor HEMEN kisa devre frene alinir (keskin dur)
                                            // false: eski yumusak fren (hiz FREN_IVME ile rampali iner, sonra serbest)
const float FREN_IVME = 0.3;                // sadece FREN_KESKIN = false iken (m/s^2)
const float V_DONUS_ORAN = 1.0;             // direksiyon TAM kirikken hiz = V_SABIT x bu oran (aradaki acilarda dogrusal). 1.0 = kapali
const float JOY_ESIK = 0.5;                 // cubugun bu kadar (0..1) itilmesi/cekilmesi komut sayilir
const bool  JOY_X_TERS = false;             // saga itince sola donuyorsa true
const bool  JOY_Y_TERS = true;              // ileri itince "geri" algiliyorsa true
const float DIREKSIYON_YUMUSAK = 0.5;       // direksiyon alcak geciren filtre (0..1, buyuk = hizli)
// Kablo kopma korumasi (sadece 10k dirence gore). 0: direnc yok (joystick dogrudan 5V/GND)
// 1: +5V ve GND hatlarina seri 10k | 2: ayrica A2 ve A3'ten GND'ye 4x10k (40k)
const uint8_t KORUMA_SEVIYE = 0;

// ================= SERI / TELEMETRI =================
const long          SERI_HIZ     = 115200;
const unsigned long TELEMETRI_MS = 50;      // CSV satiri: 20 Hz (SerialPlot icin)
const bool          MESAJ_YAZ    = true;    // '#' ile baslayan durum mesajlari (SerialPlot sorun cikarirsa false)

// ================= ZAMANLAMA =================
const unsigned long IMU_MS = 10;            // IMU okuma + Kalman tahmin: 100 Hz
const unsigned long TS_MS  = 50;            // hiz olcumu + PI: 20 Hz
const float TS = TS_MS / 1000.0;

// ================= HIZ SENSORU (ENKODER) =================
const uint8_t ENC_ORTALAMA_DARBE = 3;       // = mildeki serit sayisi (milin 1 turu). En fazla 7.
const float   ENC_DARBE_PER_TUR  = 14.4;    // tekerlek 1 turu = 3 serit x 4.8 mil turu. DOGRULA: 10 tur -> ~144
const float   TEKER_CEVRE_M      = 0.20;    // DOGRULA: pi x cap
const float   METRE_PER_DARBE    = TEKER_CEVRE_M / ENC_DARBE_PER_TUR;
const unsigned long ENC_MIN_ARALIK_US = 2000;   // daha kisa aralikli darbe = parazit
const unsigned long ENC_DURMA_MS      = 500;    // bu sure darbe yoksa hiz = 0
const float   ENC_FILTRE = 0.5;             // enkoder hizi alcak geciren filtre (0..1)

// ================= DIREKSIYON =================
// Tablo: tekerlek acisi (derece) -> servonun ortadan uzakligi (us). Ortadan ayni yone giderek olcun.
const int   SERVO_ORTA_US = 1550;          // 1560'ta arac hafif sola cekiyordu -> 10 us saga. Ince ayar arac_ana'da q/e ile bulunur
const bool  SERVO_TERS    = true;           // + aci tekerlegi SOLA ceviriyorsa true
const int   US_MIN = 900, US_MAX = 2200;    // 35 derece icin genisletildi (servo zorlanirsa daraltin)
const float ACI_ADIM = 1.0;                 // a/d tusu adimi (derece)
const float TABLO_ACI_SAG[] = {0,  1,  2,   3,   8,  20,  35};   // 35 TAHMINI: olcup duzeltin
const float TABLO_US_SAG[]  = {40, 60, 80, 100, 160, 350, 590};
const float TABLO_ACI_SOL[] = {0,  1,  2,   3,   8,  20,  35};   // sol henuz olculmedi: sagin aynisi
const float TABLO_US_SOL[]  = {40, 60, 80, 100, 160, 350, 590};

// ================= HIZ KONTROLU (PI) =================
const float KP = 60.0;                      // PWM / (m/s)
const float KI = 200.0;                     // PWM / (m/s * s)
const int   PWM_ADIM_MAX = 8;               // her TS'de PWM en fazla bu kadar degisir
const int   PWM_MIN_SUR  = 0;               // PI calisirken alt sinir (0 = kapali)
const int   PWM_MAX      = 255;
const bool  FF_KULLAN = true;               // ileri besleme: bump testlerinden statik harita v = 0.0054*(PWM-21)
const float FF_EGIM = 186.0, FF_SABIT = 21.0, FF_KAZANC = 0.9;   // PWM = 186*v + 21 (10.12 testleri)
const float FF_DONUS = 0.8;                // donerken ek PWM / derece (viraj surtunmesi). Telemetriden ayarlayin, 0 = kapali
const float IVME_MAX  = 0.5;                // hedef rampasi (m/s^2)
const float HEDEF_MAX = 1.2;                // m/s
const int   PWM_KALKIS = 55;               // durustan kalkarken PI bu PWM'den baslar (yoksa ~2 sn bekler). 0 = kapali
const float FREN_BITIS_V = 0.03;            // yumusak frende bu hizin altinda motor freni tutulur (m/s)
const unsigned long FREN_MAX_MS = 4000;     // yumusak fren en fazla bu kadar surer
const bool  SENSOR_KONTROL_AKTIF = false;   // SIMDILIK KAPALI. true: PWM yuksekken 1 sn darbe yoksa SENSOR ARIZA -> dur
const int   PWM_SENSOR_KONTROL = 120;       // (yukaridaki acikken) bu PWM ustunde kontrol edilir
const unsigned long SENSOR_ZAMAN_ASIMI_MS = 1000;

// ================= BUMP TESTI (u) =================
const int   BUMP_PWM_ALT = 60, BUMP_PWM_UST = 80;
const unsigned long BUMP_ILK_MS = 2000, BUMP_ADIM_MS = 1500;   // toplam ~5 sn, ~1.6 m yol
const uint8_t BUMP_ADIM_SAYISI = 2;         // 60 -> 80 -> 60

// ================= IMU (MPU6050) =================
const bool    IMU_VAR   = true;             // IMU bagli degilse false
const uint8_t IMU_ADRES = 0x68;             // AD0 GND ise 0x68
// imu_kalibrasyon sketch'inin cikisi (6 yuzey kalibrasyonu, 09.12.2026, birim: g):
const float ACC_OFS[3] = {0.0507, -0.0106, -0.0091};   // her eksenin sifir hatasi (g)
const float ACC_OLC[3] = {1.0080, 1.0027, 0.9816};     // her eksenin olcek duzeltmesi
const uint8_t IMU_ILERI_EKSEN  = 0;         // aracin ILERI ekseni: -X (Z yukari)
const float   IMU_ILERI_ISARET = -1.0;
const uint16_t IMU_STATIK_ORNEK = 300;      // acilista/k ile durgun kalibrasyon ornegi (100 Hz -> 3 sn)
const float   IMU_TUMLER_K = 0.005;         // yercekimi yonunu ivmeolcerle duzeltme kazanci (100 Hz'de ~2 sn)
const float   IMU_DUZELT_MAX_YAW = 10.0;    // bundan hizli donerken (derece/s) yon duzeltmesi yapilmaz
const float   ENC_IVME_FILTRE = 0.3;        // enkoderden turetilen ivmenin filtresi (IMU yon duzeltmesi icin)
// Durgunluk (ZUPT) tespiti: jiroskop ve ivme bu esiklerin altinda ZUPT_ORNEK ornek boyunca kalirsa
const float   ZUPT_GYRO_DPS = 3.0;          // derece/s
const float   ZUPT_IVME     = 0.3;          // m/s^2 (|ivme| - g)
const uint8_t ZUPT_ORNEK    = 20;           // 100 Hz'de 0.2 sn

// ================= KALMAN (hiz + ivme bias) =================
// Durum x = [v, b]. Model (ayrik zaman kinematik): v[k+1] = v[k] + dt*(a_olculen - b[k]),  b[k+1] = b[k]
const float KF_SIGMA_A = 0.5;               // ivmeolcer gurultusu + titresim (m/s^2) -> Q11 = (dt*SIGMA_A)^2
const float KF_SIGMA_B = 0.02;              // bias rastgele yuruyus (m/s^2/sqrt(s)) -> Q22 = SIGMA_B^2 * dt
const float KF_R_ENC   = 0.002;             // enkoder hizi olcum varyansi (m/s)^2
const float KF_R_ZUPT  = 0.0001;            // durgunken "hiz = 0" olcumunun varyansi
const uint8_t HIZ_KAYNAK_VARSAYILAN = 1;    // PI'nin kullandigi hiz: 0 = enkoder, 1 = Kalman (f tusu ile degisir)
// Guvenlik: Kalman enkoderden bu kadar (m/s) ve bu sure boyunca saparsa PI otomatik enkodere gecer
const float   KF_SAPMA_MAX = 0.15;
const unsigned long KF_SAPMA_MS = 500;
