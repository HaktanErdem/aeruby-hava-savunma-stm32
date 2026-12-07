#ifndef STEP_MOTOR_H
#define STEP_MOTOR_H

#include "stm32f4xx_hal.h"

#define STEP_TICK_FREKANS  10000
#define STEP_MAKS_HIZ      2000

typedef struct {
    GPIO_TypeDef     *port[4];
    uint16_t          pin[4];
    volatile int32_t  konum;
    volatile int32_t  hiz;
    volatile uint32_t biriktirici;
    volatile uint8_t  faz;
    volatile uint8_t  etkin;
    int32_t           minKonum;
    int32_t           maxKonum;
} StepMotor_t;

void    StepMotor_Baslat(StepMotor_t *motor,
                         GPIO_TypeDef *ain1Port, uint16_t ain1Pin,
                         GPIO_TypeDef *ain2Port, uint16_t ain2Pin,
                         GPIO_TypeDef *bin1Port, uint16_t bin1Pin,
                         GPIO_TypeDef *bin2Port, uint16_t bin2Pin,
                         int32_t minKonum, int32_t maxKonum);
void    StepMotor_HizAyarla(StepMotor_t *motor, int32_t adimSaniye);
void    StepMotor_Etkinlestir(StepMotor_t *motor);
void    StepMotor_Serbest(StepMotor_t *motor);
uint8_t StepMotor_Tick(StepMotor_t *motor);
uint8_t StepMotor_FazDeseni(uint8_t faz);

#endif
