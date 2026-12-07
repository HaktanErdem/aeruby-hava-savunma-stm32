#ifndef KOMUT_H
#define KOMUT_H

#include <stdint.h>

#define KOMUT_SATIR_UZUNLUK  64
#define KOMUT_MAKS_ARGUMAN   4

typedef enum {
    KOMUT_YOK = 0,
    KOMUT_HEDEF,
    KOMUT_KAYIP,
    KOMUT_LAZER,
    KOMUT_ARM,
    KOMUT_DISARM,
    KOMUT_ODAK,
    KOMUT_EV,
    KOMUT_DUR,
    KOMUT_RESET_OK,
    KOMUT_GECERSIZ
} KomutTipi;

typedef struct {
    KomutTipi tip;
    uint8_t   argumanSayisi;
    int32_t   arguman[KOMUT_MAKS_ARGUMAN];
} Komut_t;

typedef struct {
    char    satir[KOMUT_SATIR_UZUNLUK];
    uint8_t uzunluk;
    uint8_t tasti;
} KomutAyirici_t;

void        KomutAyirici_Baslat(KomutAyirici_t *ayirici);
uint8_t     KomutAyirici_Bayt(KomutAyirici_t *ayirici, uint8_t bayt, Komut_t *komut);
uint8_t     Komut_Coz(const char *satir, Komut_t *komut);
const char *Komut_Isim(KomutTipi tip);

#endif
