#include "komut.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>

typedef struct {
    const char *isim;
    KomutTipi   tip;
    uint8_t     argumanSayisi;
} KomutTanimi;

static const KomutTanimi komutTablosu[] = {
    { "HEDEF",    KOMUT_HEDEF,    2 },
    { "KAYIP",    KOMUT_KAYIP,    0 },
    { "LAZER",    KOMUT_LAZER,    1 },
    { "ARM",      KOMUT_ARM,      0 },
    { "DISARM",   KOMUT_DISARM,   0 },
    { "ODAK",     KOMUT_ODAK,     1 },
    { "EV",       KOMUT_EV,       0 },
    { "DUR",      KOMUT_DUR,      0 },
    { "RESET_OK", KOMUT_RESET_OK, 0 },
};

#define KOMUT_TABLO_BOYUT (sizeof(komutTablosu) / sizeof(komutTablosu[0]))

static int HexDeger(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static uint8_t TamSayiCoz(const char *metin, int32_t *deger)
{
    char *son;
    long sonuc;

    if (*metin == '\0') return 0;
    errno = 0;
    sonuc = strtol(metin, &son, 10);
    if (*son != '\0' || errno != 0) return 0;
    if (sonuc < -1000000L || sonuc > 1000000L) return 0;
    *deger = (int32_t)sonuc;
    return 1;
}

void KomutAyirici_Baslat(KomutAyirici_t *ayirici)
{
    ayirici->uzunluk = 0;
    ayirici->tasti = 0;
}

uint8_t KomutAyirici_Bayt(KomutAyirici_t *ayirici, uint8_t bayt, Komut_t *komut)
{
    if (bayt == '\r' || bayt == '\n')
    {
        if (ayirici->tasti)
        {
            ayirici->uzunluk = 0;
            ayirici->tasti = 0;
            komut->tip = KOMUT_GECERSIZ;
            komut->argumanSayisi = 0;
            return 1;
        }
        if (ayirici->uzunluk == 0) return 0;

        ayirici->satir[ayirici->uzunluk] = '\0';
        ayirici->uzunluk = 0;
        Komut_Coz(ayirici->satir, komut);
        return 1;
    }

    if (bayt == '$')
    {
        ayirici->uzunluk = 0;
        ayirici->tasti = 0;
    }

    if (ayirici->tasti) return 0;

    if (ayirici->uzunluk >= KOMUT_SATIR_UZUNLUK - 1)
    {
        ayirici->tasti = 1;
        return 0;
    }

    ayirici->satir[ayirici->uzunluk++] = (char)bayt;
    return 0;
}

uint8_t Komut_Coz(const char *satir, Komut_t *komut)
{
    char tampon[KOMUT_SATIR_UZUNLUK];
    char *yildiz;
    char *parca;
    char *kalan;
    size_t uzunluk;
    uint8_t i;

    komut->tip = KOMUT_GECERSIZ;
    komut->argumanSayisi = 0;

    if (satir[0] != '$') return 0;

    uzunluk = strlen(satir);
    if (uzunluk >= KOMUT_SATIR_UZUNLUK) return 0;
    memcpy(tampon, satir + 1, uzunluk);

    yildiz = strchr(tampon, '*');
    if (yildiz != NULL)
    {
        uint8_t hesaplanan = 0;
        int yuksek, dusuk;
        char *p;

        if (strlen(yildiz) != 3) return 0;
        yuksek = HexDeger(yildiz[1]);
        dusuk = HexDeger(yildiz[2]);
        if (yuksek < 0 || dusuk < 0) return 0;

        for (p = tampon; p < yildiz; p++)
        {
            hesaplanan ^= (uint8_t)*p;
        }
        if (hesaplanan != (uint8_t)((yuksek << 4) | dusuk)) return 0;
        *yildiz = '\0';
    }

    kalan = tampon;
    parca = kalan;
    kalan = strchr(kalan, ',');
    if (kalan != NULL) *kalan++ = '\0';

    for (i = 0; i < KOMUT_TABLO_BOYUT; i++)
    {
        if (strcmp(parca, komutTablosu[i].isim) == 0) break;
    }
    if (i == KOMUT_TABLO_BOYUT) return 0;

    while (kalan != NULL)
    {
        if (komut->argumanSayisi >= KOMUT_MAKS_ARGUMAN) return 0;
        parca = kalan;
        kalan = strchr(kalan, ',');
        if (kalan != NULL) *kalan++ = '\0';
        if (!TamSayiCoz(parca, &komut->arguman[komut->argumanSayisi])) return 0;
        komut->argumanSayisi++;
    }

    if (komut->argumanSayisi != komutTablosu[i].argumanSayisi)
    {
        komut->argumanSayisi = 0;
        return 0;
    }

    komut->tip = komutTablosu[i].tip;
    return 1;
}

const char *Komut_Isim(KomutTipi tip)
{
    uint8_t i;

    for (i = 0; i < KOMUT_TABLO_BOYUT; i++)
    {
        if (komutTablosu[i].tip == tip) return komutTablosu[i].isim;
    }
    return "?";
}
