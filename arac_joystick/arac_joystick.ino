// arac_joystick.ino - SecureDBW MN82: joystick ile surus (PC olmadan da, PC bagliyken de calisir)
// Dosyalar: config.h (TUM ayarlar) | joystick | motor | direksiyon | enkoder | imu | kalman | hiz_kontrol | telemetri
//
// JOYSTICK:
//   ileri it        : V_SABIT (0.45 m/s) sabit hiz (PI). Birakinca (orta) hiz KORUNUR.
//   asagi cek       : FREN_KESKIN ise motor hemen frene alinir; degilse hiz FREN_IVME ile rampali azalir.
//   sag / sol       : direksiyon (cubuk ne kadar itilirse o kadar)
//   buton           : yon degistir ILERI <-> GERI (sadece dururken). Geride hiz V_GERI.
// ACILIS: 3 sn araca ve cubuga DOKUNMAYIN (IMU ve joystick orta kalibrasyonu). LED yanip sonerken bekleyin.
// LED (D13): yavas yanip sonme = hazir degil (cubugu ortada birakin) | yanik = sabit hiz | sonuk = duruyor, hazir
//            hizli yanip sonme = ariza (joystick kablosu / hiz sensoru)
// PC BAGLIYSA (115200, SerialPlot): CSV akisi + komutlar:
//   x veya bosluk: ACIL DUR | h0.4; : sabit hizi degistir | k: IMU kalibrasyonu | f: hiz kaynagi enkoder<->Kalman
//   n: darbe sifirla | m: isaret | p: CSV ac/kapa | ?: yardim
#include "config.h"
#include "joystick.h"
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
static float    vSabit = V_SABIT;           // joystick ileri -> bu hiz (seriden h ile degisir)
static float    aciFilt = 0;                // filtreli direksiyon acisi

static bool  duruyorMu() { return motorPwm() == 0 && enkoderDuruyor(); }
static float vOlcum()    { return (hizKaynak == 1) ? kalmanHiz() : enkoderHiz(); }

static void yardim() {
  mesaj(F("JOYSTICK: ileri = sabit hiz, orta = hiz korunur, asagi = fren, buton = yon (dururken)"));
  mesaj(F("SERI: x acil dur | h0.4; sabit hiz | k IMU kalibrasyon | f hiz kaynagi | n | m | p | ?"));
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
    case 'x': case ' ': kontrolDur(); mesaj(F("ACIL DUR")); break;
    case 'h': hizGirisi = true; break;
    case 'k':
      if (duruyorMu() && kontrolMod() == MOD_BOS) imuKalibre();
      else mesaj(F("Kalibrasyon icin once durun"));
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
    default: break;
  }
}

static void seriOku() {
  while (Serial.available()) {
    char c = Serial.read();
    if ((c >= '0' && c <= '9') || c == '.') {
      if (sayiLen < sizeof(sayiBuf) - 1) sayiBuf[sayiLen++] = c;
    } else if (c == '\n' || c == '\r' || c == ';') {
      if (sayiLen > 0 && hizGirisi) {
        sayiBuf[sayiLen] = '\0';
        vSabit = constrain((float)atof(sayiBuf), 0.1f, HEDEF_MAX);
        mesajSayi(F("Joystick sabit hizi m/s = "), vSabit);
        if (kontrolMod() == MOD_PI && yon > 0) kontrolHedef(vSabit, vOlcum());
      }
      sayiLen = 0; hizGirisi = false;
    } else {
      sayiLen = 0;
      if (c != 'h') hizGirisi = false;
      komut(c);
    }
  }
}

// Joystick -> direksiyon ve hiz komutlari (her kontrol adiminda)
static void joystickSurus() {
  joyOku();

  // --- ariza veya hazir degil: duz tekerlek, hareket varsa yumusak dur
  if (joyAriza() || !joyHazir()) {
    aciFilt = 0;
    direksiyonAci(0);
    if (joyAriza()) kontrolYumusakDur(vOlcum());
    return;
  }

  // --- direksiyon: sag + / sol -
  float x = joyX();
  float hedefAci = (x >= 0) ? x * direksiyonMaxSag() : x * direksiyonMaxSol();
  aciFilt += DIREKSIYON_YUMUSAK * (hedefAci - aciFilt);
  if (hedefAci == 0 && fabs(aciFilt) < 0.3) aciFilt = 0;
  direksiyonAci(aciFilt);
  kontrolDonus(aciFilt, (aciFilt >= 0) ? direksiyonMaxSag() : direksiyonMaxSol());

  // --- hiz: ileri = sabit hiz, orta = koru, asagi = yumusak fren
  float y = joyY();
  float hedef = (yon > 0) ? vSabit : V_GERI;
  if (y > JOY_ESIK) {
    if (kontrolMod() != MOD_PI || fabs(kontrolHedefOku() - hedef) > 0.001) kontrolHedef(hedef, vOlcum());
  } else if (y < -JOY_ESIK) {
    kontrolYumusakDur(vOlcum());
  }

  // --- buton: yon degistir (sadece dururken)
  if (joyButon()) {
    if (duruyorMu() && kontrolMod() == MOD_BOS) {
      yon = -yon;
      if (yon > 0) mesaj(F("Yon: ILERI")); else mesaj(F("Yon: GERI"));
    } else {
      mesaj(F("Yon degisimi icin once durun (asagi cekin)"));
    }
  }
}

static void ledGuncelle() {
  bool ariza = joyAriza() || kontrolSensorAriza();
  if (ariza)                         digitalWrite(PIN_LED, (millis() / 80) % 2);
  else if (!joyHazir())              digitalWrite(PIN_LED, (millis() / 400) % 2);
  else if (kontrolMod() == MOD_PI)   digitalWrite(PIN_LED, HIGH);
  else if (kontrolMod() == MOD_FREN) digitalWrite(PIN_LED, (millis() / 150) % 2);
  else                               digitalWrite(PIN_LED, LOW);
}

void setup() {
  Serial.begin(SERI_HIZ);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);              // kalibrasyon bitene kadar yanik: DOKUNMAYIN
  motorBaslat();
  motorYaz(0, 1);
  direksiyonBaslat();
  enkoderBaslat();
  mesaj(F("SecureDBW arac_joystick basladi"));
  joyBaslat();
  if (IMU_VAR) {
    imuOk = imuBaslat();
    if (imuOk) imuKalibre();
    else mesaj(F("IMU OKUNAMADI: SDA=A4, SCL=A5, VCC, GND kontrol edin. Enkoder ile devam."));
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

  // 20 Hz: enkoder hizi, Kalman duzeltme, joystick, PI, motor
  if (millis() - tKontrol >= TS_MS) {
    tKontrol = millis();
    enkoderHizHesapla();
    aEnc += ENC_IVME_FILTRE * ((enkoderHiz() - vEncOnceki) / TS - aEnc);
    vEncOnceki = enkoderHiz();
    durgun = enkoderDuruyor() && (!imuOk || imuDuruyor());
    if (imuOk) {
      if (enkoderTaze()) kalmanDuzelt(enkoderHamHiz(), KF_R_ENC);
      else if (enkoderDuruyor()) kalmanDuzelt(0, KF_R_ENC);           // darbe yok = hiz ~0
      if (durgun) { kalmanDuzelt(0, KF_R_ZUPT); imuVimuSifirla(); }   // ZUPT
    }
    if (hizKaynak == 1) {                                            // Kalman saparsa enkodere gec
      if (fabs(kalmanHiz() - enkoderHiz()) > KF_SAPMA_MAX) {
        if (tSapma == 0) tSapma = millis();
        if (millis() - tSapma > KF_SAPMA_MS) {
          hizKaynak = 0; tSapma = 0;
          kalmanSifirla(enkoderHiz(), 0);
          mesaj(F("UYARI: Kalman enkoderden sapti, PI enkodere gecti (f ile geri alinir)"));
        }
      } else tSapma = 0;
    }

    joystickSurus();

    int pwm = kontrolAdim(vOlcum());
    motorYaz(pwm, yon, kontrolBosta());
    ledGuncelle();
  }

  // 20 Hz: CSV satiri
  if (telemetriAcik && millis() - tTelemetri >= TELEMETRI_MS) {
    tTelemetri = millis();
    telemetriSatir(hizKaynak, isaret, durgun);
  }
}
