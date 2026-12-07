#include "odak.h"
#include <math.h>

float Odak_SanalKaynakKonumu(void)
{
    float goruntuMesafesi = 1.0f / (1.0f / ODAK_MERCEK1_F_MM - 1.0f / ODAK_MERCEK1_KONUM_MM);
    return ODAK_MERCEK1_KONUM_MM + goruntuMesafesi;
}

float Odak_Mercek2Konumu(float hedefMesafeMm)
{
    float kaynak = Odak_SanalKaynakKonumu();
    float L = hedefMesafeMm - kaynak;
    float diskriminant = L * L - 4.0f * ODAK_MERCEK2_F_MM * L;
    float u;
    float konum;

    if (diskriminant < 0.0f) return ODAK_MERCEK2_MAX_MM;

    u = (L - sqrtf(diskriminant)) / 2.0f;
    konum = kaynak + u;

    if (konum < ODAK_MERCEK2_MIN_MM) konum = ODAK_MERCEK2_MIN_MM;
    if (konum > ODAK_MERCEK2_MAX_MM) konum = ODAK_MERCEK2_MAX_MM;
    return konum;
}

float Odak_ServoAcisi(float mercek2KonumMm)
{
    float aci = (ODAK_MERCEK2_MAX_MM - mercek2KonumMm) * 360.0f / ODAK_VIDA_ADIMI_MM;

    if (aci < 0.0f) aci = 0.0f;
    if (aci > 180.0f) aci = 180.0f;
    return aci;
}

uint16_t Odak_ServoDarbeUs(float aciDerece)
{
    if (aciDerece < 0.0f) aciDerece = 0.0f;
    if (aciDerece > 180.0f) aciDerece = 180.0f;
    return (uint16_t)(ODAK_SERVO_MIN_US + aciDerece * (ODAK_SERVO_MAX_US - ODAK_SERVO_MIN_US) / 180.0f + 0.5f);
}
