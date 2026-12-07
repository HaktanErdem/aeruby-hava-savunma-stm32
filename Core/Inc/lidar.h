#ifndef LIDAR_H
#define LIDAR_H

#include "stm32f4xx_hal.h"

#define LIDAR_ADRES          (0x10 << 1)
#define LIDAR_ZAMAN_ASIMI_MS 5
#define LIDAR_MIN_GUC        20
#define LIDAR_MIN_MESAFE_CM  30
#define LIDAR_MAX_MESAFE_CM  1200

typedef struct {
    I2C_HandleTypeDef *i2c;
    uint16_t mesafeCm;
    uint16_t guc;
    uint8_t  mod;
    uint8_t  gecerli;
    uint32_t hataSayaci;
} Lidar_t;

uint8_t Lidar_Baslat(Lidar_t *lidar, I2C_HandleTypeDef *i2c);
uint8_t Lidar_Oku(Lidar_t *lidar);
uint8_t Lidar_Coz(const uint8_t ham[7], uint16_t *mesafeCm, uint16_t *guc, uint8_t *mod);

#endif
