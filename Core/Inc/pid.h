#ifndef PID_H
#define PID_H

typedef struct {
    float kp;
    float ki;
    float kd;
    float integral;
    float integralSiniri;
    float integralPenceresi;
    float cikisSiniri;
    float oncekiHata;
    unsigned char ilkOrnek;
} PID_t;

void  PID_Baslat(PID_t *pid, float kp, float ki, float kd,
                  float cikisSiniri, float integralSiniri, float integralPenceresi);
void  PID_Sifirla(PID_t *pid);
float PID_Hesapla(PID_t *pid, float hata, float dt);

#endif
