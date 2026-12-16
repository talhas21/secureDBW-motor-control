#include "direksiyon.h"
#include "config.h"
#include <Servo.h>

static Servo servo;
static float sAci = 0;
static int   sUs = SERVO_ORTA_US;
static bool  sHam = false;

static const uint8_t N_SAG = sizeof(TABLO_ACI_SAG) / sizeof(float);
static const uint8_t N_SOL = sizeof(TABLO_ACI_SOL) / sizeof(float);

// a > 0 tekerlek acisi -> servonun ortadan uzakligi (us), dogrusal enterpolasyon
static float tabloUs(float a, const float *A, const float *U, uint8_t n) {
  if (a <= A[0]) return U[0];
  for (uint8_t i = 1; i < n; i++)
    if (a <= A[i]) return U[i - 1] + (a - A[i - 1]) * (U[i] - U[i - 1]) / (A[i] - A[i - 1]);
  return U[n - 1];
}

static int aciToUs(float a) {
  float d = 0;                                     // tam 0 derece = servo tam ortada
  if (a > 0.05)       d =  tabloUs( a, TABLO_ACI_SAG, TABLO_US_SAG, N_SAG);
  else if (a < -0.05) d = -tabloUs(-a, TABLO_ACI_SOL, TABLO_US_SOL, N_SOL);
  if (SERVO_TERS) d = -d;
  int us = SERVO_ORTA_US + (int)(d >= 0 ? d + 0.5 : d - 0.5);
  return constrain(us, US_MIN, US_MAX);
}

void direksiyonBaslat() {
  servo.attach(PIN_SERVO);
  direksiyonAci(0);
}

void direksiyonAci(float aci) {
  sAci = constrain(aci, -TABLO_ACI_SOL[N_SOL - 1], TABLO_ACI_SAG[N_SAG - 1]);
  sHam = false;
  sUs = aciToUs(sAci);
  servo.writeMicroseconds(sUs);
}

void direksiyonHamUs(int us) {
  sHam = true;
  sUs = constrain(us, US_MIN, US_MAX);
  servo.writeMicroseconds(sUs);
}

float direksiyonAciOku() { return sAci; }
int   direksiyonUs()     { return sUs; }
bool  direksiyonHam()    { return sHam; }
float direksiyonMaxSag() { return TABLO_ACI_SAG[N_SAG - 1]; }
float direksiyonMaxSol() { return TABLO_ACI_SOL[N_SOL - 1]; }
