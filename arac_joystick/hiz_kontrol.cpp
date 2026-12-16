#include "hiz_kontrol.h"
#include "config.h"
#include "enkoder.h"
#include "telemetri.h"

static uint8_t mod = MOD_BOS;
static int   pwm = 0;
static float hedef = 0, vRef = 0, integral = 0;
static unsigned long tYuksekPwm = 0;
static int8_t bumpAsama = -1;
static unsigned long tBump = 0, tFren = 0;
static bool sensorAriza = false;
static float donusAci = 0, hizCarpan = 1.0;

void kontrolDonus(float aci, float aciMax) {
  donusAci = fabs(aci);
  float oran = (aciMax > 0) ? min(donusAci / aciMax, 1.0f) : 0;
  hizCarpan = 1.0 - (1.0 - V_DONUS_ORAN) * oran;   // virajda hedef hizi dusur
}

// ileri besleme: statik harita + viraj surtunmesi
static float ileriBesleme(float v) {
  if (!FF_KULLAN || v <= 0) return 0;
  float ff = FF_KAZANC * (FF_EGIM * v + FF_SABIT) + FF_DONUS * donusAci;
  return ff < 0 ? 0 : ff;
}

void kontrolDur() {
  mod = MOD_BOS; pwm = 0; hedef = 0; vRef = 0; integral = 0; tYuksekPwm = 0; bumpAsama = -1;
}

void kontrolHedef(float h, float vSimdi) {
  h = constrain(h, 0.0f, HEDEF_MAX);
  if (h <= 0) { kontrolDur(); mesaj(F("PI KAPALI")); return; }
  if (mod != MOD_PI) {
    bool durustan = (vSimdi < 0.05 && pwm == 0);
    mod = MOD_PI; vRef = vSimdi; integral = 0; tYuksekPwm = 0; bumpAsama = -1;
    if (durustan) integral = max(0.0f, PWM_KALKIS - ileriBesleme(0.05));   // on yukle: olu bolgeyi hizli gec
  }
  sensorAriza = false;
  hedef = h;
  mesajSayi(F("PI hedef m/s = "), hedef);
}

void kontrolManuel(int dPwm) {
  if (mod != MOD_MANUEL) { hedef = 0; vRef = 0; integral = 0; bumpAsama = -1; }
  mod = MOD_MANUEL;
  pwm = constrain(pwm + dPwm, 0, PWM_MAX);
  mesajSayi(F("Elle PWM = "), pwm);
}

void kontrolYumusakDur(float vSimdi) {
  if (mod == MOD_BOS || mod == MOD_FREN) return;
  if (mod != MOD_PI) { vRef = vSimdi; integral = 0; }     // elle PWM / bump'tan geliyorsa
  mod = MOD_FREN; hedef = 0; tFren = millis(); bumpAsama = -1;
  mesaj(F("Yumusak fren"));
}

void kontrolBump() {
  kontrolDur();
  mod = MOD_BUMP; bumpAsama = 0; tBump = millis(); pwm = BUMP_PWM_ALT;
  mesaj(F("BUMP basladi"));
}

static void piAdim(float vOlc) {
  float vRefOnce = vRef;
  float hEtkin = (mod == MOD_PI) ? hedef * hizCarpan : hedef;   // virajda dusurulmus hedef
  float yavasla = (mod == MOD_FREN) ? FREN_IVME : IVME_MAX;
  if (vRef < hEtkin) vRef = min(vRef + IVME_MAX * TS, hEtkin);   // hizlanma rampasi
  else               vRef = max(vRef - yavasla * TS, hEtkin);    // yavaslama rampasi
  // Yumusak frende integral (yukun karsiligi) hizla orantili azalir; yoksa arac durmak yerine surunur
  if (mod == MOD_FREN && vRefOnce > 0.001) integral *= vRef / vRefOnce;

  float ff = ileriBesleme(vRef);
  // Takilma kurtarma: PI hareket istiyor ama teker donmuyor (virajda / tumsekte durdu) ->
  // integrali kalkis seviyesine cek; yoksa integral yavas birikir ve arac bekler
  if (mod == MOD_PI && vRef > 0.05 && enkoderDuruyor() && pwm < PWM_KALKIS)
    integral = max(integral, PWM_KALKIS - ff);
  float e = vRef - vOlc;
  float u = ff + KP * e + integral;
  int istenen = constrain((int)(u + 0.5), PWM_MIN_SUR, PWM_MAX);
  int yeni = constrain(istenen, pwm - PWM_ADIM_MAX, pwm + PWM_ADIM_MAX);
  if (pwm < PWM_MIN_SUR) yeni = PWM_MIN_SUR;
  // anti-windup (kosullu integrasyon): doyumda, hiz sinirinda veya rampa sirasinda integral birikmez
  bool ustDoyum = (istenen >= PWM_MAX && e > 0);
  bool altDoyum = (istenen <= PWM_MIN_SUR && e < 0);
  bool sinirda  = (yeni != istenen);
  bool rampada  = fabs(vRef - hEtkin) > 0.001;
  if (!ustDoyum && !altDoyum && !sinirda && !rampada) integral += KI * e * TS;
  pwm = yeni;
}

static void bumpAdim() {
  unsigned long sure = (bumpAsama == 0) ? BUMP_ILK_MS : BUMP_ADIM_MS;
  if (millis() - tBump < sure) return;
  bumpAsama++; tBump = millis();
  if (bumpAsama > BUMP_ADIM_SAYISI) { kontrolDur(); mesaj(F("BUMP bitti")); }
  else pwm = (bumpAsama % 2 == 1) ? BUMP_PWM_UST : BUMP_PWM_ALT;
}

// Guvenlik: guclu PWM var ama darbe gelmiyor (sensor koptu / arac takildi) -> dur
static void sensorKontrol() {
  if (!SENSOR_KONTROL_AKTIF) return;
  if (pwm >= PWM_SENSOR_KONTROL) {
    if (tYuksekPwm == 0) tYuksekPwm = millis();
    if (millis() - max(enkoderSonDarbeMs(), tYuksekPwm) > SENSOR_ZAMAN_ASIMI_MS) {
      kontrolDur();
      sensorAriza = true;
      mesaj(F("SENSOR ARIZA: PWM var ama darbe yok, durduruldu"));
    }
  } else {
    tYuksekPwm = 0;
  }
}

int kontrolAdim(float vOlc) {
  if (mod == MOD_PI)        { piAdim(vOlc); sensorKontrol(); }
  else if (mod == MOD_FREN && FREN_KESKIN) {
    // keskin fren: PWM hemen 0, EN'ler acik -> BTS7960 motoru kisa devre eder (dinamik fren)
    pwm = 0; vRef = 0; integral = 0;
    if (vOlc < FREN_BITIS_V || millis() - tFren > FREN_MAX_MS) { kontrolDur(); mesaj(F("Durdu")); }
  }
  else if (mod == MOD_FREN) {
    piAdim(vOlc); sensorKontrol();
    if (mod == MOD_FREN && ((vRef <= 0.001 && vOlc < FREN_BITIS_V) || millis() - tFren > FREN_MAX_MS)) {
      kontrolDur(); mesaj(F("Durdu"));
    }
  }
  else if (mod == MOD_BUMP) { bumpAdim();   sensorKontrol(); }
  else if (mod == MOD_BOS)  { pwm = 0; }
  return pwm;
}

uint8_t kontrolMod()      { return mod; }
bool    kontrolBosta()    { return !FREN_KESKIN && mod == MOD_FREN && pwm == 0; }
bool    kontrolSensorAriza() { return sensorAriza; }
float   kontrolHedefOku() { return hedef; }
float   kontrolVref()     { return vRef; }
