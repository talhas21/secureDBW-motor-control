// imu.h - MPU6050: okuma, kalibrasyon, yercekimini cikarma, durgunluk (ZUPT) tespiti
#pragma once
#include <Arduino.h>
bool    imuBaslat();                   // kayitlari ayarlar; sensor yoksa false
bool    imuStatikKalibrasyon();        // ~3 sn KIPIRDATMAYIN: jiroskop bias, yercekimi yonu, yerel g
bool    imuGuncelle(float aIleriBilinen);  // her IMU_MS'de; aIleriBilinen: enkoderden ileri ivme (m/s^2)
bool    imuHazir();
float   imuIleriIvme();                // yercekimi cikarilmis ileri ivme (m/s^2), ileri hizlanma +
float   imuYawHizi();                  // dikey eksen etrafinda donus hizi (derece/s), sola donus +
float   imuEgim();                     // burun yukari egim (derece)
bool    imuDuruyor();                  // IMU sakin (sabit hizda da sakin gorunebilir: enkoderle birlikte kullanin)
float   imuDt();                       // son iki okuma arasi sure (s)
float   imuVimu();                     // SADECE ivme entegrasyonuyla hiz (kayma gosterimi icin)
void    imuVimuSifirla();
float   imuG();                        // kalibrasyonda olculen yerel g (m/s^2)
uint8_t imuWhoAmI();
