#include "pid.h"

static float Sinirla(float deger, float sinir)
{
    if (deger > sinir) return sinir;
    if (deger < -sinir) return -sinir;
    return deger;
}

void PID_Baslat(PID_t *pid, float kp, float ki, float kd,
                float cikisSiniri, float integralSiniri, float integralPenceresi)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->cikisSiniri = cikisSiniri;
    pid->integralSiniri = integralSiniri;
    pid->integralPenceresi = integralPenceresi;
    PID_Sifirla(pid);
}

void PID_Sifirla(PID_t *pid)
{
    pid->integral = 0.0f;
    pid->oncekiHata = 0.0f;
    pid->ilkOrnek = 1;
}

float PID_Hesapla(PID_t *pid, float hata, float dt)
{
    float turev = 0.0f;
    float cikis;

    if (dt <= 0.0f) return 0.0f;

    if (!pid->ilkOrnek)
    {
        turev = (hata - pid->oncekiHata) / dt;
    }
    pid->ilkOrnek = 0;
    pid->oncekiHata = hata;

    if (hata < pid->integralPenceresi && hata > -pid->integralPenceresi)
    {
        pid->integral = Sinirla(pid->integral + hata * dt, pid->integralSiniri);
    }

    cikis = pid->kp * hata + pid->ki * pid->integral + pid->kd * turev;
    return Sinirla(cikis, pid->cikisSiniri);
}
