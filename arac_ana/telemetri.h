// telemetri.h - SerialPlot icin CSV satiri ve '#' durum mesajlari
#pragma once
#include <Arduino.h>
void telemetriBaslik();
void telemetriSatir(uint8_t hizKaynak, uint16_t isaret, bool durgun);
void mesaj(const __FlashStringHelper *s);
void mesajSayi(const __FlashStringHelper *s, float x);
