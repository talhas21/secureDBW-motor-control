#include "telemetri.h"
#include "config.h"
#include "motor.h"
#include "direksiyon.h"
#include "enkoder.h"
#include "imu.h"
#include "kalman.h"
#include "hiz_kontrol.h"

// Kanal sirasi (SerialPlot'ta kanal isimleri bu siraya gore):
//  1 t_ms      2 mod (0 bos,1 elle,2 PI,3 bump,4 yumusak fren)  3 hedef  4 v_ref  5 pwm  6 yon  7 aci
//  8 darbe     9 v_ham (enkoder, filtresiz)  10 v_enc (enkoder, filtreli)  11 v_kf (Kalman)
// 12 b_kf (Kalman ivme bias)  13 a_ileri (yercekimsiz ileri ivme)  14 v_imu (sadece ivme entegrali)
// 15 yaw_hizi (derece/s)  16 egim (derece)  17 duruyor (ZUPT: IMU sakin VE darbe yok, 0/1)  18 kaynak (0 enk,1 KF)  19 isaret
void telemetriBaslik() {
  Serial.println(F("t_ms,mod,hedef,v_ref,pwm,yon,aci,darbe,v_ham,v_enc,v_kf,b_kf,a_ileri,v_imu,yaw_hizi,egim,duruyor,kaynak,isaret"));
}

static void yazF(float x, uint8_t d){ Serial.print(','); Serial.print(x, d); }
static void yazN(long x)           { Serial.print(','); Serial.print(x); }

void telemetriSatir(uint8_t hizKaynak, uint16_t isaret, bool durgun) {
  Serial.print(millis());
  yazN(kontrolMod()); yazF(kontrolHedefOku(), 2); yazF(kontrolVref(), 3);
  yazN(motorPwm()); yazN(motorYon()); yazF(direksiyonAciOku(), 1);
  yazN((long)enkoderDarbe()); yazF(enkoderHamHiz(), 3); yazF(enkoderHiz(), 3);
  yazF(kalmanHiz(), 3); yazF(kalmanBias(), 3);
  yazF(imuIleriIvme(), 3); yazF(imuVimu(), 3); yazF(imuYawHizi(), 1); yazF(imuEgim(), 1);
  yazN(durgun ? 1 : 0); yazN(hizKaynak); yazN(isaret);
  Serial.println();
}

void mesaj(const __FlashStringHelper *s) {
  if (!MESAJ_YAZ) return;
  Serial.print(F("# ")); Serial.println(s);
}

void mesajSayi(const __FlashStringHelper *s, float x) {
  if (!MESAJ_YAZ) return;
  Serial.print(F("# ")); Serial.print(s); Serial.println(x, 2);
}
