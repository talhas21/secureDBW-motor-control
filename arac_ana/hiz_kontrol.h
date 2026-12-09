// hiz_kontrol.h - PI hiz kontrolu, elle PWM, bump testi
#pragma once
#include <Arduino.h>
enum KontrolMod : uint8_t { MOD_BOS = 0, MOD_MANUEL = 1, MOD_PI = 2, MOD_BUMP = 3 };
void    kontrolDur();                          // PWM 0, her sey kapali
void    kontrolHedef(float hedef, float vSimdi);   // PI'yi baslat / hedefi degistir (m/s); 0 = dur
void    kontrolManuel(int dPwm);               // elle PWM (+/-), PI kapanir
void    kontrolBump();                         // acik cevrim bump testi
int     kontrolAdim(float vOlc);               // her TS'de cagirin; motora gidecek PWM'i dondurur
uint8_t kontrolMod();
float   kontrolHedefOku();
float   kontrolVref();
