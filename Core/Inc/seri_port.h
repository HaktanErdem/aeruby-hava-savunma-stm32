#ifndef SERI_PORT_H
#define SERI_PORT_H

#include "stm32f4xx_hal.h"

#define SERI_RX_BOYUT 256
#define SERI_TX_BOYUT 512

void     SeriPort_Baslat(UART_HandleTypeDef *uart);
uint8_t  SeriPort_BaytAl(uint8_t *bayt);
uint16_t SeriPort_Yaz(const char *metin);
void     SeriPort_RxTamamlandi(UART_HandleTypeDef *uart);
void     SeriPort_TxTamamlandi(UART_HandleTypeDef *uart);
void     SeriPort_Hata(UART_HandleTypeDef *uart);

#endif
