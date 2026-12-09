// imu_kalibrasyon.ino - MPU6050 kalibrasyonu (tek basina calisir, arac_ana'dan bagimsiz)
// Baglanti: SDA A4, SCL A5, VCC 5V, GND. Seri 115200, satir sonu: Enter (PuTTY) / "Newline" (Serial Monitor)
//
// ADIMLAR (ekrandaki yonergeleri izleyin):
//  1) Durgun olcum: jiroskop bias'i ve gurultuler (5 sn kipirdatmayin)
//  2) 6 yuzey: araci (veya sensoru) 6 FARKLI yuzeyi uzerine koyun, her seferinde Enter.
//     Sira onemli degil; hangi eksenin yukari baktigini kod kendisi bulur.
//  3) Ileri ekseni: araci normal koyun, Enter'a basin ve 2 sn icinde elle ILERI dogru kisa ve hizlica itin.
//  4) Cikti: config.h'e yapistirilacak satirlar. Sonra 'v' ile dogrulama: her yonde |ivme| = 1.000 g olmali.
#include <Wire.h>

const uint8_t ADRES = 0x68;
const float G0 = 9.80665;

// ---------- dusuk seviye ----------
void yaz(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADRES); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

uint8_t oku8(uint8_t reg) {
  Wire.beginTransmission(ADRES); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return 0xFF;
  if (Wire.requestFrom(ADRES, (uint8_t)1) != 1) return 0xFF;
  return Wire.read();
}

bool oku(float a[3], float w[3]) {      // a: g (+-2 g), w: derece/s (+-500)
  Wire.beginTransmission(ADRES); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(ADRES, (uint8_t)14) != 14) return false;
  int16_t r[7];
  for (uint8_t i = 0; i < 7; i++) { uint8_t h = Wire.read(), l = Wire.read(); r[i] = (int16_t)((h << 8) | l); }
  for (uint8_t i = 0; i < 3; i++) { a[i] = r[i] / 16384.0; w[i] = r[4 + i] / 65.5; }
  return true;
}

void bekleEnter() {
  while (Serial.available()) Serial.read();
  while (true) {
    if (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') break; }
  }
  delay(50);
  while (Serial.available()) Serial.read();
}

// n ornek ortalama ve std (ivme g, jiroskop derece/s). Basarisiz okuma sayilmaz.
bool olc(uint16_t n, float am[3], float as[3], float wm[3], float ws[3]) {
  float sa[3] = {0}, sa2[3] = {0}, sw[3] = {0}, sw2[3] = {0}, a[3], w[3];
  uint16_t k = 0;
  for (uint16_t i = 0; i < n; i++) {
    if (oku(a, w)) {
      for (uint8_t j = 0; j < 3; j++) { sa[j] += a[j]; sa2[j] += a[j] * a[j]; sw[j] += w[j]; sw2[j] += w[j] * w[j]; }
      k++;
    }
    delay(10);
  }
  if (k < n / 2) return false;
  for (uint8_t j = 0; j < 3; j++) {
    am[j] = sa[j] / k; as[j] = sqrt(max(0.0f, sa2[j] / k - am[j] * am[j]));
    wm[j] = sw[j] / k; ws[j] = sqrt(max(0.0f, sw2[j] / k - wm[j] * wm[j]));
  }
  return true;
}

void yaz3(const __FlashStringHelper *ad, const float v[3], uint8_t d) {
  Serial.print(ad);
  for (uint8_t j = 0; j < 3; j++) { Serial.print(j ? F(", ") : F(" ")); Serial.print(v[j], d); }
  Serial.println();
}

// ---------- sonuclar ----------
float gyroBias[3], gyroStd[3], accStd[3];
float yuzey[3][2];                       // [eksen][0: +yukari, 1: -yukari] ortalama (g)
bool  alindi[3][2];
float ofs[3], olcek[3];
uint8_t ileriEksen = 0;
float ileriIsaret = 1;
char  eksenAdi[3] = {'X', 'Y', 'Z'};

void adim1() {
  Serial.println(F("\n== 1) DURGUN OLCUM: araci duz zemine koyun, Enter'a basin, 5 sn KIPIRDATMAYIN"));
  bekleEnter();
  float am[3];
  while (!olc(500, am, accStd, gyroBias, gyroStd) || max(gyroStd[0], max(gyroStd[1], gyroStd[2])) > 1.0) {
    Serial.println(F("   Kipirdama veya okuma hatasi var, tekrar. Enter"));
    bekleEnter();
  }
  yaz3(F("   jiroskop bias (derece/s):"), gyroBias, 3);
  yaz3(F("   jiroskop gurultu std (derece/s):"), gyroStd, 3);
  yaz3(F("   ivme gurultu std (g):"), accStd, 4);
}

void adim2() {
  Serial.println(F("\n== 2) 6 YUZEY: araci her seferinde FARKLI bir yuzeyi uzerine koyun (on, arka, sag, sol, tavan, taban)"));
  Serial.println(F("   Koyun, elinizi cekin, Enter. 2 sn kipirdatmayin."));
  uint8_t kalan = 6;
  while (kalan > 0) {
    Serial.print(F("   Kalan yuzey: ")); Serial.print(kalan); Serial.println(F(" -> Enter"));
    bekleEnter();
    float am[3], as[3], wm[3], ws[3];
    if (!olc(200, am, as, wm, ws) || max(as[0], max(as[1], as[2])) > 0.02) {
      Serial.println(F("   Kipirdadi veya okuma hatasi, bu yuzeyi tekrarlayin."));
      continue;
    }
    uint8_t e = 0;
    for (uint8_t j = 1; j < 3; j++) if (fabs(am[j]) > fabs(am[e])) e = j;
    if (fabs(am[e]) < 0.8) { Serial.println(F("   Hicbir eksen dik degil, araci duz koyun.")); continue; }
    uint8_t s = (am[e] > 0) ? 0 : 1;
    if (alindi[e][s]) { Serial.println(F("   Bu yuzey zaten alindi, baska bir yuzey.")); continue; }
    yuzey[e][s] = am[e]; alindi[e][s] = true; kalan--;
    Serial.print(F("   Alindi: ")); Serial.print(s ? '-' : '+'); Serial.print(eksenAdi[e]);
    Serial.print(F(" yukari, olculen = ")); Serial.print(am[e], 4); Serial.println(F(" g"));
  }
  for (uint8_t j = 0; j < 3; j++) {
    ofs[j]   = (yuzey[j][0] + yuzey[j][1]) / 2.0;
    olcek[j] = 2.0 / (yuzey[j][0] - yuzey[j][1]);
  }
}

void adim3() {
  Serial.println(F("\n== 3) ILERI EKSENI: araci normal (tekerlekleri uzerinde) koyun."));
  Serial.println(F("   Enter'a basin, sonra 2 sn icinde araci elle ILERI dogru kisa ve hizlica itin."));
  bekleEnter();
  float am[3], as[3], wm[3], ws[3];
  olc(30, am, as, wm, ws);                           // kisa taban olcum
  uint8_t yukari = 0;
  for (uint8_t j = 1; j < 3; j++) if (fabs(am[j]) > fabs(am[yukari])) yukari = j;
  float tepe[3] = {0, 0, 0}, ilkIsaret[3] = {0, 0, 0}, a[3], w[3];
  for (uint16_t i = 0; i < 250; i++) {               // 2.5 sn
    if (oku(a, w)) {
      for (uint8_t j = 0; j < 3; j++) {
        float d = a[j] - am[j];
        if (fabs(d) > fabs(tepe[j])) tepe[j] = d;
        if (ilkIsaret[j] == 0 && fabs(d) > 0.08) ilkIsaret[j] = (d > 0) ? 1 : -1;
      }
    }
    delay(10);
  }
  uint8_t e = (yukari == 0) ? 1 : 0;
  for (uint8_t j = 0; j < 3; j++) if (j != yukari && fabs(tepe[j]) > fabs(tepe[e])) e = j;
  if (ilkIsaret[e] == 0) {
    Serial.println(F("   Itme algilanmadi (cok yavas?). Varsayilan birakildi; adimi tekrar icin karti resetleyin."));
    return;
  }
  ileriEksen = e; ileriIsaret = ilkIsaret[e];
  Serial.print(F("   Yukari bakan eksen: ")); Serial.println(eksenAdi[yukari]);
  Serial.print(F("   Ileri eksen: ")); Serial.print(ileriIsaret > 0 ? '+' : '-'); Serial.println(eksenAdi[e]);
}

void sonuc() {
  Serial.println(F("\n== 4) config.h'e YAPISTIRIN (eski satirlarin yerine):"));
  Serial.print(F("const float ACC_OFS[3] = {"));
  for (uint8_t j = 0; j < 3; j++) { if (j) Serial.print(F(", ")); Serial.print(ofs[j], 4); }
  Serial.println(F("};"));
  Serial.print(F("const float ACC_OLC[3] = {"));
  for (uint8_t j = 0; j < 3; j++) { if (j) Serial.print(F(", ")); Serial.print(olcek[j], 4); }
  Serial.println(F("};"));
  Serial.print(F("const uint8_t IMU_ILERI_EKSEN  = ")); Serial.print(ileriEksen); Serial.println(F(";"));
  Serial.print(F("const float   IMU_ILERI_ISARET = ")); Serial.print(ileriIsaret, 1); Serial.println(F(";"));
  float sigmaA = max(accStd[0], max(accStd[1], accStd[2])) * G0;
  Serial.print(F("// Durgun ivme gurultusu = ")); Serial.print(sigmaA, 3);
  Serial.println(F(" m/s^2. KF_SIGMA_A bunun 5-10 kati olsun (motor titresimi)."));
  Serial.println(F("// Jiroskop bias'i arac_ana her acilista kendisi olcer (sicaklikla degistigi icin)."));
  Serial.println(F("\n'v' + Enter: dogrulama (araci cevirin, |a| hep ~1.000 g olmali). Durdurmak icin Enter."));
}

void dogrula() {
  float a[3], w[3];
  while (!Serial.available()) {
    if (oku(a, w)) {
      float n = 0;
      for (uint8_t j = 0; j < 3; j++) { a[j] = (a[j] - ofs[j]) * olcek[j]; n += a[j] * a[j]; }
      Serial.print(F("ax ")); Serial.print(a[0], 3); Serial.print(F("  ay ")); Serial.print(a[1], 3);
      Serial.print(F("  az ")); Serial.print(a[2], 3); Serial.print(F("  |a| ")); Serial.println(sqrt(n), 3);
    }
    delay(200);
  }
  while (Serial.available()) Serial.read();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);
#endif
  delay(200);
  uint8_t who = oku8(0x75);
  Serial.print(F("\nMPU WHO_AM_I = 0x")); Serial.println(who, HEX);
  if (who == 0xFF || who == 0x00) {
    Serial.println(F("IMU CEVAP VERMIYOR: SDA=A4, SCL=A5, VCC=5V, GND kontrol edin, karti resetleyin."));
    while (true) {}
  }
  if (who != 0x68) Serial.println(F("(0x68 degil: klon/MPU6500 olabilir, genelde yine calisir)"));
  yaz(0x6B, 0x01); delay(100);
  yaz(0x1A, 0x03); yaz(0x19, 4); yaz(0x1B, 0x08); yaz(0x1C, 0x00);   // arac_ana ile ayni ayarlar
  adim1();
  adim2();
  adim3();
  sonuc();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'v') { while (Serial.available()) Serial.read(); delay(50); while (Serial.available()) Serial.read(); dogrula(); }
  }
}
