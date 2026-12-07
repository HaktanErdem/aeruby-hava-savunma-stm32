#include "seri_port.h"
#include <string.h>

static UART_HandleTypeDef *port;

static uint8_t           rxBayt;
static uint8_t           rxTampon[SERI_RX_BOYUT];
static volatile uint16_t rxBas;
static volatile uint16_t rxSon;

static uint8_t           txTampon[SERI_TX_BOYUT];
static volatile uint16_t txBas;
static volatile uint16_t txSon;
static volatile uint16_t txGonderilen;
static volatile uint8_t  txMesgul;

static void GonderimiBaslat(void)
{
    uint16_t uzunluk;

    if (txMesgul || txBas == txSon) return;

    uzunluk = (txBas > txSon) ? (uint16_t)(txBas - txSon) : (uint16_t)(SERI_TX_BOYUT - txSon);
    txGonderilen = uzunluk;
    txMesgul = 1;

    if (HAL_UART_Transmit_IT(port, &txTampon[txSon], uzunluk) != HAL_OK)
    {
        txMesgul = 0;
    }
}

void SeriPort_Baslat(UART_HandleTypeDef *uart)
{
    port = uart;
    rxBas = rxSon = 0;
    txBas = txSon = 0;
    txGonderilen = 0;
    txMesgul = 0;
    HAL_UART_Receive_IT(port, &rxBayt, 1);
}

uint8_t SeriPort_BaytAl(uint8_t *bayt)
{
    if (rxSon == rxBas) return 0;
    *bayt = rxTampon[rxSon];
    rxSon = (uint16_t)((rxSon + 1) % SERI_RX_BOYUT);
    return 1;
}

uint16_t SeriPort_Yaz(const char *metin)
{
    uint16_t uzunluk = (uint16_t)strlen(metin);
    uint16_t bos;
    uint16_t i;
    uint32_t primask;

    primask = __get_PRIMASK();
    __disable_irq();

    bos = (uint16_t)((txSon + SERI_TX_BOYUT - txBas - 1) % SERI_TX_BOYUT);
    if (uzunluk > bos)
    {
        __set_PRIMASK(primask);
        return 0;
    }

    for (i = 0; i < uzunluk; i++)
    {
        txTampon[txBas] = (uint8_t)metin[i];
        txBas = (uint16_t)((txBas + 1) % SERI_TX_BOYUT);
    }
    GonderimiBaslat();

    __set_PRIMASK(primask);
    return uzunluk;
}

void SeriPort_RxTamamlandi(UART_HandleTypeDef *uart)
{
    uint16_t sonraki;

    if (uart->Instance != port->Instance) return;

    sonraki = (uint16_t)((rxBas + 1) % SERI_RX_BOYUT);
    if (sonraki != rxSon)
    {
        rxTampon[rxBas] = rxBayt;
        rxBas = sonraki;
    }
    HAL_UART_Receive_IT(port, &rxBayt, 1);
}

void SeriPort_TxTamamlandi(UART_HandleTypeDef *uart)
{
    if (uart->Instance != port->Instance) return;

    txSon = (uint16_t)((txSon + txGonderilen) % SERI_TX_BOYUT);
    txMesgul = 0;
    GonderimiBaslat();
}

void SeriPort_Hata(UART_HandleTypeDef *uart)
{
    if (uart->Instance != port->Instance) return;

    if (uart->RxState == HAL_UART_STATE_READY)
    {
        HAL_UART_Receive_IT(port, &rxBayt, 1);
    }
}
