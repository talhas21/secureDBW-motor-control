// motor.h - BTS7960 surucu
#pragma once
#include <Arduino.h>
void motorBaslat();
void motorYaz(int pwm, int8_t yon, bool bosta = false);   // pwm 0..255, yon +1/-1. pwm 0 = fren, bosta = serbest
int  motorPwm();
int8_t motorYon();
