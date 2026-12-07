#include "step_motor.h"

static const uint8_t yarimAdimTablosu[8] = {
    0x8, 0xA, 0x2, 0x6, 0x4, 0x5, 0x1, 0x9
};

uint8_t StepMotor_FazDeseni(uint8_t faz)
{
    return yarimAdimTablosu[faz & 0x07];
}

static void CikislariYaz(StepMotor_t *motor, uint8_t desen)
{
    uint8_t i;

    for (i = 0; i < 4; i++)
    {
        GPIO_PinState durum = (desen & (0x8 >> i)) ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(motor->port[i], motor->pin[i], durum);
    }
}

void StepMotor_Baslat(StepMotor_t *motor,
                      GPIO_TypeDef *ain1Port, uint16_t ain1Pin,
                      GPIO_TypeDef *ain2Port, uint16_t ain2Pin,
                      GPIO_TypeDef *bin1Port, uint16_t bin1Pin,
                      GPIO_TypeDef *bin2Port, uint16_t bin2Pin,
                      int32_t minKonum, int32_t maxKonum)
{
    motor->port[0] = ain1Port; motor->pin[0] = ain1Pin;
    motor->port[1] = ain2Port; motor->pin[1] = ain2Pin;
    motor->port[2] = bin1Port; motor->pin[2] = bin1Pin;
    motor->port[3] = bin2Port; motor->pin[3] = bin2Pin;
    motor->konum = 0;
    motor->hiz = 0;
    motor->biriktirici = 0;
    motor->faz = 0;
    motor->minKonum = minKonum;
    motor->maxKonum = maxKonum;
    motor->etkin = 0;
    CikislariYaz(motor, 0);
}

void StepMotor_HizAyarla(StepMotor_t *motor, int32_t adimSaniye)
{
    if (adimSaniye > STEP_MAKS_HIZ) adimSaniye = STEP_MAKS_HIZ;
    if (adimSaniye < -STEP_MAKS_HIZ) adimSaniye = -STEP_MAKS_HIZ;
    motor->hiz = adimSaniye;
}

void StepMotor_Etkinlestir(StepMotor_t *motor)
{
    motor->hiz = 0;
    motor->biriktirici = 0;
    CikislariYaz(motor, StepMotor_FazDeseni(motor->faz));
    motor->etkin = 1;
}

void StepMotor_Serbest(StepMotor_t *motor)
{
    motor->etkin = 0;
    motor->hiz = 0;
    CikislariYaz(motor, 0);
}

uint8_t StepMotor_Tick(StepMotor_t *motor)
{
    int32_t hiz = motor->hiz;
    int32_t yon;
    int32_t yeniKonum;

    if (!motor->etkin || hiz == 0)
    {
        motor->biriktirici = 0;
        return 0;
    }

    yon = (hiz > 0) ? 1 : -1;
    motor->biriktirici += (uint32_t)(hiz * yon);
    if (motor->biriktirici < STEP_TICK_FREKANS) return 0;
    motor->biriktirici -= STEP_TICK_FREKANS;

    yeniKonum = motor->konum + yon;
    if (yeniKonum < motor->minKonum || yeniKonum > motor->maxKonum)
    {
        motor->biriktirici = 0;
        return 0;
    }

    motor->faz = (uint8_t)((motor->faz + yon) & 0x07);
    motor->konum = yeniKonum;
    CikislariYaz(motor, StepMotor_FazDeseni(motor->faz));
    return 1;
}
