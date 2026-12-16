// hiz_kontrol.h - PI hiz kontrolu, yumusak fren, elle PWM, bump testi
#pragma once
#include <Arduino.h>
enum KontrolMod : uint8_t { MOD_BOS = 0, MOD_MANUEL = 1, MOD_PI = 2, MOD_BUMP = 3, MOD_FREN = 4 };
void    kontrolDur();                          // PWM 0, her sey kapali
void    kontrolHedef(float hedef, float vSimdi);   // PI'yi baslat / hedefi degistir (m/s); 0 = dur
void    kontrolManuel(int dPwm);               // elle PWM (+/-), PI kapanir
void    kontrolBump();                         // acik cevrim bump testi
void    kontrolYumusakDur(float vSimdi);       // hiz FREN_IVME ile rampali iner, sonra durur
bool    kontrolBosta();                        // motor serbest birakilmali mi (yumusak frende PWM 0)
bool    kontrolSensorAriza();                  // son durus sensor arizasi yuzunden mi (yeni hedefle silinir)
void    kontrolDonus(float aciDerece, float aciMax); // direksiyon acisi: viraj ileri beslemesi + virajda yavaslama
int     kontrolAdim(float vOlc);               // her TS'de cagirin; motora gidecek PWM'i dondurur
uint8_t kontrolMod();
float   kontrolHedefOku();
float   kontrolVref();
