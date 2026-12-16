#include "motor.h"
#include "config.h"

static int    sPwm = 0;
static int8_t sYon = 1;

void motorBaslat() {
  pinMode(PIN_R_EN, OUTPUT); pinMode(PIN_L_EN, OUTPUT);
  analogWrite(PIN_RPWM, 0); analogWrite(PIN_LPWM, 0);
  digitalWrite(PIN_R_EN, HIGH); digitalWrite(PIN_L_EN, HIGH);
}

void motorYaz(int pwm, int8_t yon, bool bosta) {
  sPwm = constrain(pwm, 0, 255);
  sYon = (yon >= 0) ? 1 : -1;
  if (bosta && sPwm == 0) {            // serbest birak (BTS7960 EN low): fren yok, arac kendi yavaslar
    analogWrite(PIN_RPWM, 0); analogWrite(PIN_LPWM, 0);
    digitalWrite(PIN_R_EN, LOW); digitalWrite(PIN_L_EN, LOW);
    return;
  }
  digitalWrite(PIN_R_EN, HIGH); digitalWrite(PIN_L_EN, HIGH);
  if (sYon > 0) { analogWrite(PIN_LPWM, 0); analogWrite(PIN_RPWM, sPwm); }
  else          { analogWrite(PIN_RPWM, 0); analogWrite(PIN_LPWM, sPwm); }
}

int    motorPwm() { return sPwm; }
int8_t motorYon() { return sYon; }
