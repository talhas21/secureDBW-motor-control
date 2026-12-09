// arac_ana.ino - SecureDBW MN82: ana dosya (setup, loop, komutlar)
// Dosyalar: config.h (TUM ayarlar) | motor | direksiyon | enkoder | imu | kalman | hiz_kontrol | telemetri
// Seri: 115200 baud. SerialPlot ile canli cizim + CSV kayit, komutlar "Commands" sekmesinden.
//
// KOMUTLAR (harfler tek basina, sayilar Enter ile):
//   h0.3 + Enter : 0.3 m/s sabit hiz (PI).  h0 + Enter veya x veya bosluk: DUR
//                  (Enter yerine ';' de olur: "h0.3;" -> SerialPlot komut butonlari icin)
//   w / s        : elle PWM +10 / -10 (PI kapanir)
//   u            : bump testi (PWM 60 -> 80 -> 60, acik cevrim)
//   r            : yon degistir (sadece dururken)
//   10 + Enter   : direksiyon 10 derece saga (-10 sola) | a / d: -1 / +1 derece | c: orta
//   q / e        : servo ham -10 / +10 us (direksiyon tablosu olcumu icin)
//   k            : IMU durgun kalibrasyonu (3 sn KIPIRDATMAYIN, sadece dururken)
//   f            : PI hiz kaynagi: enkoder <-> Kalman
//   n            : darbe sayacini sifirla | m: isaret (isaret kanali 1 artar) | p: CSV ac/kapa | ?: yardim
#include "config.h"
#include "motor.h"
#include "direksiyon.h"
#include "enkoder.h"
#include "imu.h"
#include "kalman.h"
#include "hiz_kontrol.h"
#include "telemetri.h"

static int8_t   yon = 1;
static uint8_t  hizKaynak = HIZ_KAYNAK_VARSAYILAN;
static uint16_t isaret = 0;
static bool     imuOk = false, telemetriAcik = true;
static unsigned long tImu = 0, tKontrol = 0, tTelemetri = 0;
static char     sayiBuf[10];
static uint8_t  sayiLen = 0;
static bool     hizGirisi = false;
static bool     durgun = true;              // ZUPT: IMU sakin VE enkoderden darbe yok
static float    aEnc = 0, vEncOnceki = 0;   // enkoder hizinin turevi (m/s^2)
static unsigned long tSapma = 0;            // Kalman-enkoder farkinin basladigi an (0: fark yok)

static bool duruyorMu() { return motorPwm() == 0 && enkoderDuruyor(); }

static void yardim() {
  mesaj(F("h0.3+Enter hiz | x dur | w/s elle PWM | u bump | r yon | sayi+Enter aci | a/d/c direksiyon"));
  mesaj(F("q/e servo us | k IMU kalibrasyon | f hiz kaynagi | n darbe sifirla | m isaret | p CSV | ? yardim"));
}

static void imuKalibre() {
  if (!imuOk) { mesaj(F("IMU yok")); return; }
  mesaj(F("IMU kalibrasyonu: 3 sn KIPIRDATMAYIN"));
  if (imuStatikKalibrasyon()) {
    kalmanSifirla(0, 0);
    mesajSayi(F("IMU tamam, yerel g = "), imuG());
  } else {
    mesaj(F("IMU kalibrasyonu BASARISIZ (arac kipirdadi?). k ile tekrar deneyin"));
  }
}

static void komut(char c) {
  switch (c) {
    case 'x': case ' ': kontrolDur(); mesaj(F("DUR")); break;
    case 'w': kontrolManuel(+10); break;
    case 's': kontrolManuel(-10); break;
    case 'u': kontrolBump(); break;
    case 'h': hizGirisi = true; break;
    case 'r':
      if (duruyorMu()) {
        yon = -yon;
        if (yon > 0) mesaj(F("Yon: ILERI")); else mesaj(F("Yon: GERI"));
      }
      else mesaj(F("Once durun (x)"));
      break;
    case 'a': direksiyonAci(direksiyonAciOku() - ACI_ADIM); break;
    case 'd': direksiyonAci(direksiyonAciOku() + ACI_ADIM); break;
    case 'c': direksiyonAci(0); break;
    case 'q': direksiyonHamUs(direksiyonUs() - 10); mesajSayi(F("servo us = "), direksiyonUs()); break;
    case 'e': direksiyonHamUs(direksiyonUs() + 10); mesajSayi(F("servo us = "), direksiyonUs()); break;
    case 'k':
      if (duruyorMu() && kontrolMod() == MOD_BOS) imuKalibre();
      else mesaj(F("Kalibrasyon icin once durun (x)"));
      break;
    case 'f':
      if (!imuOk) { mesaj(F("IMU yok, kaynak enkoder")); hizKaynak = 0; break; }
      hizKaynak = 1 - hizKaynak; tSapma = 0;
      if (hizKaynak) kalmanSifirla(enkoderHiz(), kalmanBias());
      if (hizKaynak) mesaj(F("PI hiz kaynagi: KALMAN")); else mesaj(F("PI hiz kaynagi: ENKODER"));
      break;
    case 'n': enkoderSifirla(); mesaj(F("darbe = 0")); break;
    case 'm': isaret++; break;
    case 'p': telemetriAcik = !telemetriAcik; if (telemetriAcik) telemetriBaslik(); break;
    case '?': yardim(); break;
    default: break;                    // tanimsiz karakter: yok say
  }
}

static void seriOku() {
  while (Serial.available()) {
    char c = Serial.read();
    if ((c >= '0' && c <= '9') || c == '-' || c == '.') {
      if (sayiLen < sizeof(sayiBuf) - 1) sayiBuf[sayiLen++] = c;
    } else if (c == '\n' || c == '\r' || c == ';') {     // ';' = Enter (SerialPlot komutlari icin)
      if (sayiLen > 0) {
        sayiBuf[sayiLen] = '\0'; sayiLen = 0;
        float x = atof(sayiBuf);
        if (hizGirisi) kontrolHedef(x, hizKaynak ? kalmanHiz() : enkoderHiz());
        else           direksiyonAci(x);
      }
      hizGirisi = false;
    } else {
      sayiLen = 0;
      if (c != 'h') hizGirisi = false;
      komut(c);
    }
  }
}

void setup() {
  Serial.begin(SERI_HIZ);
  motorBaslat();
  motorYaz(0, 1);
  direksiyonBaslat();
  enkoderBaslat();
  mesaj(F("SecureDBW arac_ana basladi"));
  if (IMU_VAR) {
    imuOk = imuBaslat();
    if (imuOk) {
      if (MESAJ_YAZ) { Serial.print(F("# MPU WHO_AM_I = 0x")); Serial.println(imuWhoAmI(), HEX); }
      imuKalibre();
    } else {
      mesaj(F("IMU OKUNAMADI: SDA=A4, SCL=A5, VCC, GND kontrol edin. Enkoder ile devam."));
    }
  }
  if (!imuOk) hizKaynak = 0;
  yardim();
  telemetriBaslik();
  tImu = tKontrol = tTelemetri = millis();
}

void loop() {
  seriOku();
  enkoderGuncelle();

  // 100 Hz: IMU oku, yercekimini cikar, Kalman tahmin adimi
  if (imuOk && millis() - tImu >= IMU_MS) {
    tImu = millis();
    if (imuGuncelle(aEnc * yon)) kalmanTahmin(imuIleriIvme() * yon, imuDt());
  }

  // 20 Hz: enkoder hizi, Kalman duzeltme (enkoder + ZUPT), PI, motor
  if (millis() - tKontrol >= TS_MS) {
    tKontrol = millis();
    enkoderHizHesapla();
    aEnc += ENC_IVME_FILTRE * ((enkoderHiz() - vEncOnceki) / TS - aEnc);
    vEncOnceki = enkoderHiz();
    durgun = enkoderDuruyor() && (!imuOk || imuDuruyor());
    if (imuOk) {
      if (enkoderTaze()) kalmanDuzelt(enkoderHamHiz(), KF_R_ENC);
      if (durgun) { kalmanDuzelt(0, KF_R_ZUPT); imuVimuSifirla(); }   // ZUPT
    }
    // Guvenlik: Kalman enkoderden uzun sure saparsa enkodere gec (orn. tekerlek havada, IMU koptu)
    if (hizKaynak == 1) {
      if (fabs(kalmanHiz() - enkoderHiz()) > KF_SAPMA_MAX) {
        if (tSapma == 0) tSapma = millis();
        if (millis() - tSapma > KF_SAPMA_MS) {
          hizKaynak = 0; tSapma = 0;
          kalmanSifirla(enkoderHiz(), 0);
          mesaj(F("UYARI: Kalman enkoderden sapti, PI enkodere gecti (f ile geri alinir)"));
        }
      } else tSapma = 0;
    }
    float vOlc = (hizKaynak == 1) ? kalmanHiz() : enkoderHiz();
    motorYaz(kontrolAdim(vOlc), yon);
  }

  // 20 Hz: CSV satiri
  if (telemetriAcik && millis() - tTelemetri >= TELEMETRI_MS) {
    tTelemetri = millis();
    telemetriSatir(hizKaynak, isaret, durgun);
  }
}