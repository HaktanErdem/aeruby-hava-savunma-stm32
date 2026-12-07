#include "lidar.h"

static uint8_t okumaKomutu[3] = { 0x01, 0x02, 0x07 };
static uint8_t hamVeri[7];

static uint8_t HazirOlmasiniBekle(I2C_HandleTypeDef *i2c)
{
    uint32_t baslangic = HAL_GetTick();

    while (HAL_I2C_GetState(i2c) != HAL_I2C_STATE_READY)
    {
        if (HAL_GetTick() - baslangic > LIDAR_ZAMAN_ASIMI_MS) return 0;
    }
    return HAL_I2C_GetError(i2c) == HAL_I2C_ERROR_NONE;
}

static void HattiKurtar(I2C_HandleTypeDef *i2c)
{
    HAL_I2C_DeInit(i2c);
    HAL_I2C_Init(i2c);
}

uint8_t Lidar_Coz(const uint8_t ham[7], uint16_t *mesafeCm, uint16_t *guc, uint8_t *mod)
{
    uint16_t mesafe;
    uint16_t sinyal;

    if (ham[0] != 0x01) return 0;

    mesafe = (uint16_t)(ham[2] | (ham[3] << 8));
    sinyal = (uint16_t)(ham[4] | (ham[5] << 8));

    *mesafeCm = mesafe;
    *guc = sinyal;
    *mod = ham[6];

    if (mesafe == 0xFFFF || sinyal < LIDAR_MIN_GUC) return 0;
    if (mesafe < LIDAR_MIN_MESAFE_CM || mesafe > LIDAR_MAX_MESAFE_CM) return 0;
    return 1;
}

uint8_t Lidar_Baslat(Lidar_t *lidar, I2C_HandleTypeDef *i2c)
{
    lidar->i2c = i2c;
    lidar->mesafeCm = 0;
    lidar->guc = 0;
    lidar->mod = 0;
    lidar->gecerli = 0;
    lidar->hataSayaci = 0;

    return HAL_I2C_IsDeviceReady(i2c, LIDAR_ADRES, 3, 10) == HAL_OK;
}

uint8_t Lidar_Oku(Lidar_t *lidar)
{
    if (HAL_I2C_Master_Seq_Transmit_IT(lidar->i2c, LIDAR_ADRES, okumaKomutu,
                                       sizeof(okumaKomutu), I2C_FIRST_FRAME) != HAL_OK
        || !HazirOlmasiniBekle(lidar->i2c))
    {
        HattiKurtar(lidar->i2c);
        lidar->gecerli = 0;
        lidar->hataSayaci++;
        return 0;
    }

    if (HAL_I2C_Master_Seq_Receive_IT(lidar->i2c, LIDAR_ADRES, hamVeri,
                                      sizeof(hamVeri), I2C_LAST_FRAME) != HAL_OK
        || !HazirOlmasiniBekle(lidar->i2c))
    {
        HattiKurtar(lidar->i2c);
        lidar->gecerli = 0;
        lidar->hataSayaci++;
        return 0;
    }

    lidar->gecerli = Lidar_Coz(hamVeri, &lidar->mesafeCm, &lidar->guc, &lidar->mod);
    return lidar->gecerli;
}
