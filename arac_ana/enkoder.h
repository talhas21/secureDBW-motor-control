// enkoder.h - TCRT5000 darbe sayaci ve hiz (milin tam turu uzerinden)
#pragma once
#include <Arduino.h>
void  enkoderBaslat();
void  enkoderGuncelle();               // her loop'ta: yeni darbe var mi
void  enkoderHizHesapla();             // her TS'de: hiz hesapla + filtrele
float enkoderHiz();                    // filtreli hiz (m/s)
float enkoderHamHiz();                 // filtresiz hiz (m/s)
unsigned long enkoderDarbe();          // toplam darbe
void  enkoderSifirla();
bool  enkoderTaze();                   // son cagridan beri yeni hiz bilgisi var mi (okununca silinir)
bool  enkoderDuruyor();                // ENC_DURMA_MS boyunca darbe yok
unsigned long enkoderSonDarbeMs();     // son darbenin millis() zamani
