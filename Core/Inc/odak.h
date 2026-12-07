#ifndef ODAK_H
#define ODAK_H

#include <stdint.h>

#define ODAK_MERCEK1_F_MM        100.0f
#define ODAK_MERCEK2_F_MM        300.0f
#define ODAK_MERCEK1_KONUM_MM    75.0f
#define ODAK_MERCEK2_MIN_MM      91.0f
#define ODAK_MERCEK2_MAX_MM      95.0f
#define ODAK_VIDA_ADIMI_MM       8.0f

#define ODAK_SERVO_MIN_US        500
#define ODAK_SERVO_MAX_US        2500

float    Odak_SanalKaynakKonumu(void);
float    Odak_Mercek2Konumu(float hedefMesafeMm);
float    Odak_ServoAcisi(float mercek2KonumMm);
uint16_t Odak_ServoDarbeUs(float aciDerece);

#endif
