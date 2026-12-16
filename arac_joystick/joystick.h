// joystick.h - HW-504 joystick: eksenler (-1..1), orta kalibrasyonu, kablo kopma tespiti, buton
#pragma once
#include <Arduino.h>
void  joyBaslat();                     // acilista: orta degerini olcer (cubuga DOKUNMAYIN)
void  joyOku();                        // her kontrol adiminda
float joyX();                          // -1 (sol) .. +1 (sag)
float joyY();                          // -1 (geri/asagi) .. +1 (ileri)
bool  joyHazir();                      // cubuk acilistan/arizadan sonra 0.5 sn ortada kaldi
bool  joyAriza();                      // kablo kopuk olabilir (sadece KORUMA_SEVIYE > 0 iken)
bool  joyButon();                      // butona yeni basildi mi (okununca silinir)
