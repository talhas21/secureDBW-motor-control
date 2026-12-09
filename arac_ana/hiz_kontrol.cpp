#include "hiz_kontrol.h"
#include "config.h"
#include "enkoder.h"
#include "telemetri.h"

static uint8_t mod = MOD_BOS;
static int   pwm = 0;
static float hedef = 0, vRef = 0, integral = 0;
static unsigned long tYuksekPwm = 0;
static int8_t bumpAsama = -1;
static unsigned long tBump = 0;

void kontrolDur() {
  mod = MOD_BOS; pwm = 0; hedef = 0; vRef = 0; integral = 0; tYuksekPwm = 0; bumpAsama = -1;
}

void kontrolHedef(float h, float vSimdi) {
  h = constrain(h, 0.0f, HEDEF_MAX);
  if (h <= 0) { kontrolDur(); mesaj(F("PI KAPALI")); return; }
  if (mod != MOD_PI) { mod = MOD_PI; vRef = vSimdi; integral = 0; tYuksekPwm = 0; bumpAsama = -1; }
  hedef = h;
  mesajSayi(F("PI hedef m/s = "), hedef);
}

void kontrolManuel(int dPwm) {
  if (mod != MOD_MANUEL) { hedef = 0; vRef = 0; integral = 0; bumpAsama = -1; }
  mod = MOD_MANUEL;
  pwm = constrain(pwm + dPwm, 0, PWM_MAX);
  mesajSayi(F("Elle PWM = "), pwm);
}

void kontrolBump() {
  kontrolDur();
  mod = MOD_BUMP; bumpAsama = 0; tBump = millis(); pwm = BUMP_PWM_ALT;
  mesaj(F("BUMP basladi"));
}

static void piAdim(float vOlc) {
  float adim = IVME_MAX * TS;                       // hedef rampasi
  if (vRef < hedef) vRef = min(vRef + adim, hedef);
  else              vRef = max(vRef - adim, hedef);

  float ff = FF_KULLAN ? FF_KAZANC * (FF_EGIM * vRef + FF_SABIT) : 0;
  if (ff < 0) ff = 0;
  float e = vRef - vOlc;
  float u = ff + KP * e + integral;
  int istenen = constrain((int)(u + 0.5), PWM_MIN_SUR, PWM_MAX);
  int yeni = constrain(istenen, pwm - PWM_ADIM_MAX, pwm + PWM_ADIM_MAX);
  if (pwm < PWM_MIN_SUR) yeni = PWM_MIN_SUR;
  // anti-windup (kosullu integrasyon): doyumda, hiz sinirinda veya rampa sirasinda integral birikmez
  bool ustDoyum = (istenen >= PWM_MAX && e > 0);
  bool altDoyum = (istenen <= PWM_MIN_SUR && e < 0);
  bool sinirda  = (yeni != istenen);
  bool rampada  = fabs(vRef - hedef) > 0.001;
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
  if (pwm >= PWM_SENSOR_KONTROL) {
    if (tYuksekPwm == 0) tYuksekPwm = millis();
    if (millis() - max(enkoderSonDarbeMs(), tYuksekPwm) > SENSOR_ZAMAN_ASIMI_MS) {
      kontrolDur();
      mesaj(F("SENSOR ARIZA: PWM var ama darbe yok, durduruldu"));
    }
  } else {
    tYuksekPwm = 0;
  }
}

int kontrolAdim(float vOlc) {
  if (mod == MOD_PI)        { piAdim(vOlc); sensorKontrol(); }
  else if (mod == MOD_BUMP) { bumpAdim();   sensorKontrol(); }
  else if (mod == MOD_BOS)  { pwm = 0; }
  return pwm;
}

uint8_t kontrolMod()      { return mod; }
float   kontrolHedefOku() { return hedef; }
float   kontrolVref()     { return vRef; }
