// kalman.h - 2 durumlu Kalman: x = [v, b] (hiz, ivme bias'i)
// Tahmin:   v[k+1] = v[k] + dt*(a[k] - b[k]),  b[k+1] = b[k]       (a: IMU ileri ivme)
// Duzeltme: z = v + gurultu                                         (z: enkoder hizi veya ZUPT'ta 0)
#pragma once
#include <Arduino.h>
void  kalmanSifirla(float v0, float b0);
void  kalmanTahmin(float a, float dt);
void  kalmanDuzelt(float z, float R);
float kalmanHiz();
float kalmanBias();
float kalmanPv();                      // hiz belirsizligi (varyans)
