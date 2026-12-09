// motor.h - BTS7960 surucu
#pragma once
#include <Arduino.h>
void motorBaslat();
void motorYaz(int pwm, int8_t yon);   // pwm 0..255, yon +1 ileri / -1 geri. pwm 0 = fren
int  motorPwm();
int8_t motorYon();
