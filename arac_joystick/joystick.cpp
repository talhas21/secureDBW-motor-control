#include "joystick.h"
#include "config.h"
#include "telemetri.h"

// Direnc seviyesine gore normal ham aralik ve ariza esikleri (10k ile bolucu hesabi)
static const int HAM_MIN   = (KORUMA_SEVIYE == 0) ? 30   : (KORUMA_SEVIYE == 1) ? 355 : 305;
static const int HAM_MAX   = (KORUMA_SEVIYE == 0) ? 1000 : (KORUMA_SEVIYE == 1) ? 670 : 572;
static const int OLU_BOLGE = (KORUMA_SEVIYE == 0) ? 40   : (KORUMA_SEVIYE == 1) ? 20  : 15;
static const int ARIZA_ALT = 150;
static const int ARIZA_UST = (KORUMA_SEVIYE == 1) ? 900 : 630;
static const uint8_t ARIZA_SAYI = 2;          // ust uste bu kadar hatali okuma = ariza

static int xOrta = 512, yOrta = 512;
static float x = 0, y = 0;
static bool hazir = false, ariza = false, butonOnceki = HIGH, butonYeni = false;
static uint8_t arizaSay = 0;
static unsigned long tOrtada = 0, tButon = 0;

static int ortaOlc(uint8_t pin) {
  long s = 0;
  for (uint8_t i = 0; i < 32; i++) { s += analogRead(pin); delay(2); }
  return (int)(s / 32);
}

static float eksen(int ham, int orta, bool ters) {
  int fark = ham - orta;
  float e = 0;
  if (fark > OLU_BOLGE)       e = (float)(fark - OLU_BOLGE) / (HAM_MAX - orta - OLU_BOLGE);
  else if (fark < -OLU_BOLGE) e = (float)(fark + OLU_BOLGE) / (orta - HAM_MIN - OLU_BOLGE);
  e = constrain(e, -1.0f, 1.0f);
  return ters ? -e : e;
}

void joyBaslat() {
  pinMode(PIN_JOY_SW, INPUT_PULLUP);
  delay(50);
  xOrta = ortaOlc(PIN_JOY_X);
  yOrta = ortaOlc(PIN_JOY_Y);
  const int ceyrek = (HAM_MAX - HAM_MIN) / 4;
  if (xOrta < HAM_MIN + ceyrek || xOrta > HAM_MAX - ceyrek || yOrta < HAM_MIN + ceyrek || yOrta > HAM_MAX - ceyrek) {
    mesaj(F("UYARI: joystick orta degeri beklenmedik (kablo / KORUMA_SEVIYE?)"));
    xOrta = constrain(xOrta, HAM_MIN + ceyrek, HAM_MAX - ceyrek);
    yOrta = constrain(yOrta, HAM_MIN + ceyrek, HAM_MAX - ceyrek);
  }
}

void joyOku() {
  int hx = analogRead(PIN_JOY_X), hy = analogRead(PIN_JOY_Y);

  if (KORUMA_SEVIYE > 0) {
    bool hatali = hx < ARIZA_ALT || hx > ARIZA_UST || hy < ARIZA_ALT || hy > ARIZA_UST;
    if (hatali) {
      if (arizaSay < ARIZA_SAYI) arizaSay++;
      if (arizaSay >= ARIZA_SAYI && !ariza) { ariza = true; hazir = false; tOrtada = 0; mesaj(F("ARIZA: joystick kablosu?")); }
    } else {
      arizaSay = 0;
      if (ariza) { ariza = false; mesaj(F("Joystick duzeldi, cubugu ortada birakin")); }
    }
  }

  x = ariza ? 0 : eksen(hx, xOrta, JOY_X_TERS);
  y = ariza ? 0 : eksen(hy, yOrta, JOY_Y_TERS);

  if (!hazir && !ariza) {                      // guvenlik: cubuk 0.5 sn ortada kalmadan surus yok
    if (y == 0) {
      if (tOrtada == 0) tOrtada = millis();
      if (millis() - tOrtada > 500) { hazir = true; mesaj(F("Joystick HAZIR")); }
    } else tOrtada = 0;
  }

  bool b = digitalRead(PIN_JOY_SW);
  if (b == LOW && butonOnceki == HIGH && millis() - tButon > 300) { tButon = millis(); butonYeni = true; }
  butonOnceki = b;
}

float joyX()     { return x; }
float joyY()     { return y; }
bool  joyHazir() { return hazir; }
bool  joyAriza() { return ariza; }
bool  joyButon() { bool b = butonYeni; butonYeni = false; return b; }
