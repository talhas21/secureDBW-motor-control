// direksiyon.h - servo, tekerlek acisi tablosu
#pragma once
#include <Arduino.h>
void  direksiyonBaslat();
void  direksiyonAci(float aci);        // tekerlek acisi (derece): + sag, - sol
void  direksiyonHamUs(int us);         // kalibrasyon icin servoya dogrudan us
float direksiyonAciOku();
int   direksiyonUs();
bool  direksiyonHam();                 // true: q/e ile ham us modunda
float direksiyonMaxSag();
float direksiyonMaxSol();
