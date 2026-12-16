#include "enkoder.h"
#include "config.h"

static volatile unsigned long vSayi = 0, vSonUs = 0;
static volatile unsigned long vZaman[8];          // son 8 darbenin zamani (halka tampon)
static volatile uint8_t vIdx = 0;

static unsigned long oncekiSayi = 0, tSonDegisim = 0;
static float darbeHz = 0, vHam = 0, vFilt = 0;
static bool taze = false;

static void enkoderISR() {
  unsigned long simdi = micros();
  if (simdi - vSonUs < ENC_MIN_ARALIK_US) return;
  vSonUs = simdi;
  vZaman[vIdx] = simdi;
  vIdx = (vIdx + 1) & 7;
  vSayi++;
}

void enkoderBaslat() {
  pinMode(PIN_ENKODER, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENKODER), enkoderISR, FALLING);
}

// Frekans = son ENC_ORTALAMA_DARBE araligi (milin tam 1 turu): seritler esit aralikli olmasa da dogru
void enkoderGuncelle() {
  noInterrupts();
  unsigned long sayi = vSayi;
  uint8_t i = vIdx;
  unsigned long tSon  = vZaman[(uint8_t)(i - 1) & 7];
  unsigned long tEski = vZaman[(uint8_t)(i - 1 - ENC_ORTALAMA_DARBE) & 7];
  interrupts();
  if (sayi != oncekiSayi) {
    oncekiSayi = sayi; tSonDegisim = millis(); taze = true;
    if (sayi > ENC_ORTALAMA_DARBE && tSon != tEski)
      darbeHz = ENC_ORTALAMA_DARBE * 1e6 / (float)(tSon - tEski);
  } else if (millis() - tSonDegisim > ENC_DURMA_MS) {
    darbeHz = 0;
  }
}

void enkoderHizHesapla() {
  float v = darbeHz * METRE_PER_DARBE;
  noInterrupts();
  unsigned long sayi = vSayi;
  unsigned long tRef = vZaman[(uint8_t)(vIdx - ENC_ORTALAMA_DARBE) & 7];
  interrupts();
  if (darbeHz > 0 && sayi >= ENC_ORTALAMA_DARBE) {
    // siradaki darbe "simdi" gelseydi tam turun hizi bu olurdu: hiz bundan buyuk olamaz
    float gecen = (micros() - tRef) / 1e6;
    if (gecen > 0) {
      float ust = ENC_ORTALAMA_DARBE * METRE_PER_DARBE / gecen;
      if (ust < v) { v = ust; taze = true; }
    }
  }
  vHam = v;
  vFilt += ENC_FILTRE * (vHam - vFilt);
}

float enkoderHiz()    { return vFilt; }
float enkoderHamHiz() { return vHam; }
unsigned long enkoderDarbe() { noInterrupts(); unsigned long s = vSayi; interrupts(); return s; }
void  enkoderSifirla() { noInterrupts(); vSayi = 0; interrupts(); oncekiSayi = 0; darbeHz = 0; }
bool  enkoderTaze() { bool t = taze; taze = false; return t; }
bool  enkoderDuruyor() { return darbeHz == 0; }
unsigned long enkoderSonDarbeMs() { return tSonDegisim; }
