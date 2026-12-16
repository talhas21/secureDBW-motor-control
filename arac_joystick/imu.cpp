#include "imu.h"
#include "config.h"
#include <Wire.h>

static const float G0 = 9.80665;
static float gBias[3] = {0, 0, 0};       // jiroskop bias (derece/s)
static float u[3] = {0, 0, 1};           // govde ekseninde "yukari" birim vektoru (yercekiminin tersi)
static float gYerel = G0;
static float aIleri = 0, yawHizi = 0, egim = 0, dtSon = IMU_MS / 1000.0, vImu = 0;
static uint8_t sakinSay = 0, who = 0;
static bool duruyor = false, hazir = false;
static unsigned long tSon = 0;

static void yaz(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(IMU_ADRES); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

static uint8_t oku8(uint8_t reg) {
  Wire.beginTransmission(IMU_ADRES); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  if (Wire.requestFrom(IMU_ADRES, (uint8_t)1) != 1) return 0xFF;
  return Wire.read();
}

static bool hamOku(int16_t r[7]) {       // ax ay az sicaklik gx gy gz (ham)
  Wire.beginTransmission(IMU_ADRES); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(IMU_ADRES, (uint8_t)14) != 14) return false;
  for (uint8_t i = 0; i < 7; i++) {
    uint8_t h = Wire.read(), l = Wire.read();
    r[i] = (int16_t)((h << 8) | l);
  }
  return true;
}

// ham -> ivme (m/s^2, ofset/olcek duzeltilmis) ve aci hizi (derece/s, bias cikarilmis)
static void cevir(const int16_t r[7], float f[3], float w[3]) {
  for (uint8_t i = 0; i < 3; i++) {
    f[i] = (r[i] / 16384.0 - ACC_OFS[i]) * ACC_OLC[i] * G0;   // +-2 g
    w[i] = r[4 + i] / 65.5 - gBias[i];                        // +-500 derece/s
  }
}

static float norm3(const float v[3]) { return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

bool imuBaslat() {
  Wire.begin();
  Wire.setClock(400000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);       // kablo koparsa I2C kilitlenmesin
#endif
  who = oku8(0x75);
  yaz(0x6B, 0x01);                       // uykudan cik, saat = jiroskop PLL
  delay(100);
  yaz(0x1A, 0x03);                       // DLPF ~44 Hz
  yaz(0x19, 4);                          // 200 Hz ornekleme
  yaz(0x1B, 0x08);                       // jiroskop +-500 derece/s
  yaz(0x1C, 0x00);                       // ivme +-2 g
  int16_t r[7];
  hazir = hamOku(r);
  tSon = micros();
  return hazir;
}

bool imuStatikKalibrasyon() {
  if (!hazir) return false;
  float eskiBias[3] = {gBias[0], gBias[1], gBias[2]};
  gBias[0] = gBias[1] = gBias[2] = 0;
  float sw[3] = {0, 0, 0}, sw2[3] = {0, 0, 0}, sf[3] = {0, 0, 0}, sf2[3] = {0, 0, 0};
  uint16_t n = 0;
  int16_t r[7]; float f[3], w[3];
  for (uint16_t k = 0; k < IMU_STATIK_ORNEK; k++) {
    if (hamOku(r)) {
      cevir(r, f, w);
      for (uint8_t i = 0; i < 3; i++) { sw[i] += w[i]; sw2[i] += w[i] * w[i]; sf[i] += f[i]; sf2[i] += f[i] * f[i]; }
      n++;
    }
    delay(IMU_MS);
  }
  if (n < IMU_STATIK_ORNEK / 2) { memcpy(gBias, eskiBias, sizeof(gBias)); return false; }
  float m[3], gStdMax = 0, aStdMax = 0;
  for (uint8_t i = 0; i < 3; i++) {
    float gm = sw[i] / n, am = sf[i] / n;
    float gs = sqrt(max(0.0f, sw2[i] / n - gm * gm)), as = sqrt(max(0.0f, sf2[i] / n - am * am));
    gBias[i] = gm; m[i] = am;
    if (gs > gStdMax) gStdMax = gs;
    if (as > aStdMax) aStdMax = as;
  }
  if (gStdMax > 1.0 || aStdMax > 0.2) {  // kalibrasyon sirasinda kipirdatildi
    memcpy(gBias, eskiBias, sizeof(gBias));
    return false;
  }
  gYerel = norm3(m);
  for (uint8_t i = 0; i < 3; i++) u[i] = m[i] / gYerel;
  vImu = 0; sakinSay = ZUPT_ORNEK; duruyor = true;
  tSon = micros();
  return true;
}

bool imuGuncelle(float aIleriBilinen) {
  if (!hazir) return false;
  unsigned long simdi = micros();
  float dt = (simdi - tSon) / 1e6;
  tSon = simdi;
  if (dt <= 0 || dt > 0.1) dt = IMU_MS / 1000.0;
  dtSon = dt;

  int16_t r[7]; float f[3], w[3];
  if (!hamOku(r)) return false;
  cevir(r, f, w);

  // 1) "yukari" vektorunu jiroskopla dondur: u' = -w x u
  float wr[3] = {w[0] * (float)DEG_TO_RAD, w[1] * (float)DEG_TO_RAD, w[2] * (float)DEG_TO_RAD};
  float c0 = wr[1] * u[2] - wr[2] * u[1];
  float c1 = wr[2] * u[0] - wr[0] * u[2];
  float c2 = wr[0] * u[1] - wr[1] * u[0];
  u[0] -= c0 * dt; u[1] -= c1 * dt; u[2] -= c2 * dt;

  // 2) ivmeolcerle yavasca duzelt. Olculen ivmeden enkoderin gordugu ileri ivme cikarilir ki
  //    hizlanma "egim" sanilmasin. Viraj donerken (merkezcil ivme) ve sarsintida duzeltme yapilmaz.
  float fn = norm3(f);
  float fd[3] = {f[0], f[1], f[2]};
  fd[IMU_ILERI_EKSEN] -= IMU_ILERI_ISARET * aIleriBilinen;
  float fdn = norm3(fd);
  if (fdn > 0 && fabs(fdn - gYerel) < 0.05 * gYerel && fabs(yawHizi) < IMU_DUZELT_MAX_YAW)
    for (uint8_t i = 0; i < 3; i++) u[i] += IMU_TUMLER_K * (fd[i] / fdn - u[i]);
  float un = norm3(u);
  for (uint8_t i = 0; i < 3; i++) u[i] /= un;

  // 3) yercekimini cikar: dogrusal ivme = olculen - g * yukari
  aIleri = IMU_ILERI_ISARET * (f[IMU_ILERI_EKSEN] - gYerel * u[IMU_ILERI_EKSEN]);
  yawHizi = w[0] * u[0] + w[1] * u[1] + w[2] * u[2];              // dikey eksen etrafinda donus
  egim = asin(constrain(IMU_ILERI_ISARET * u[IMU_ILERI_EKSEN], -1.0f, 1.0f)) * RAD_TO_DEG;

  // 4) durgunluk tespiti (ZUPT)
  float wn = norm3(w);
  if (wn < ZUPT_GYRO_DPS && fabs(fn - gYerel) < ZUPT_IVME) { if (sakinSay < 255) sakinSay++; }
  else sakinSay = 0;
  duruyor = (sakinSay >= ZUPT_ORNEK);

  // 5) sadece ivmeden hiz (karsilastirma icin). Sifirlama ana dosyada: IMU VE enkoder durgunken.
  //    (Sabit hizda IMU da "durgun" gorunebilir; bu yuzden IMU tek basina sifirlamaz.)
  vImu += aIleri * dt;
  return true;
}

bool    imuHazir()      { return hazir; }
float   imuIleriIvme()  { return aIleri; }
float   imuYawHizi()    { return yawHizi; }
float   imuEgim()       { return egim; }
bool    imuDuruyor()    { return duruyor; }
float   imuDt()         { return dtSon; }
float   imuVimu()       { return vImu; }
void    imuVimuSifirla(){ vImu = 0; }
float   imuG()          { return gYerel; }
uint8_t imuWhoAmI()     { return who; }
