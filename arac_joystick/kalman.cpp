#include "kalman.h"
#include "config.h"

static float v = 0, b = 0;
static float P00 = 0.01, P01 = 0, P10 = 0, P11 = 0.01;

void kalmanSifirla(float v0, float b0) {
  v = v0; b = b0;
  P00 = 0.01; P01 = 0; P10 = 0; P11 = 0.01;
}

void kalmanTahmin(float a, float dt) {
  v += dt * (a - b);                   // burada v kisa sure negatif olabilir: bias'in ogrenilmesi icin gerekli
  // P = F P F' + Q,  F = [1 -dt; 0 1]
  float q00 = (dt * KF_SIGMA_A) * (dt * KF_SIGMA_A);
  float q11 = KF_SIGMA_B * KF_SIGMA_B * dt;
  float p00 = P00 - dt * (P01 + P10) + dt * dt * P11 + q00;
  float p01 = P01 - dt * P11;
  float p10 = P10 - dt * P11;
  P00 = p00; P01 = p01; P10 = p10; P11 += q11;
}

void kalmanDuzelt(float z, float R) {
  // H = [1 0]
  float S = P00 + R;
  float K0 = P00 / S, K1 = P10 / S;
  float y = z - v;
  v += K0 * y;  b += K1 * y;
  float p00 = P00, p01 = P01;
  P00 -= K0 * p00; P01 -= K0 * p01;
  P10 -= K1 * p00; P11 -= K1 * p01;
}

float kalmanHiz()  { return v < 0 ? 0 : v; }   // hiz buyuklugu (geri viteste de pozitif)
float kalmanBias() { return b; }
float kalmanPv()   { return P00; }
