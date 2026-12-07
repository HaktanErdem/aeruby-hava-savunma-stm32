#define main firmware_main
#include "../Core/Src/main.c"
#undef main

#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

GPIO_TypeDef mockGPIOA, mockGPIOB, mockGPIOD, mockGPIOE;
TIM_TypeDef mockTIM6, mockTIM13, mockTIM14;
I2C_TypeDef mockI2C1;
USART_TypeDef mockUSART2;

static uint64_t simdiUs = 0;
static uint32_t primask = 0;
static int isrIcinde = 0;
static int tim6Aktif = 0;
static jmp_buf bitis;
static uint64_t bitisUs;
static int hata = 0;
static int kontrolSayisi = 0;

static UART_HandleTypeDef *uartH;
static uint8_t *rxHedef = NULL;
static char rxKuyruk[4096];
static size_t rxBas = 0, rxSon = 0;
static uint64_t rxSonrakiUs = 0;
static uint64_t txBitisUs = 0;
static int txBekliyor = 0;
static char cikti[200000];
static size_t ciktiUzunluk = 0;

typedef struct { uint32_t ms; char metin[80]; } Satir;
static Satir satirlar[20000];
static int satirSayisi = 0;
static char satirTampon[128];
static size_t satirUzunluk = 0;

static uint16_t lidarCm = 520;
static int i2cHataEnjekte = 0;
static uint32_t i2cIslemSayisi = 0;

#define KONTROL(kosul, mesaj) do { kontrolSayisi++; if (!(kosul)) { printf("  HATA [t=%u ms] %s (satir %d)\n", (unsigned)(simdiUs / 1000), mesaj, __LINE__); hata++; } } while (0)

void __disable_irq(void) { primask = 1; }
uint32_t __get_PRIMASK(void) { return primask; }
void __set_PRIMASK(uint32_t d) { primask = d; }

HAL_StatusTypeDef HAL_Init(void) { return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *a) { (void)a; return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *a, uint32_t b) { (void)a; (void)b; return HAL_OK; }
void HAL_NVIC_SetPriority(IRQn_Type i, uint32_t a, uint32_t b) { (void)i; (void)a; (void)b; }
void HAL_NVIC_EnableIRQ(IRQn_Type i) { (void)i; }
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *h) { (void)h; }

void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *i) { (void)p; (void)i; }
void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState d) { if (d) p->ODR |= pin; else p->ODR &= ~(uint32_t)pin; }
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *p, uint16_t pin) { return (p->ODR & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET; }
void HAL_GPIO_TogglePin(GPIO_TypeDef *p, uint16_t pin) { p->ODR ^= pin; }

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h) { h->Instance->ARR = h->Init.Period; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *h, TIM_OC_InitTypeDef *c, uint32_t ch) { (void)ch; h->Instance->CCR1 = c->Pulse; return HAL_OK; }
HAL_StatusTypeDef HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *h, TIM_MasterConfigTypeDef *c) { (void)h; (void)c; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *h, uint32_t ch) { (void)h; (void)ch; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h) { if (h->Instance == TIM6) tim6Aktif = 1; return HAL_OK; }

HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t a, uint32_t d, uint32_t s) { (void)h; (void)d; (void)s; return a == (0x10 << 1) ? HAL_OK : HAL_ERROR; }
HAL_StatusTypeDef HAL_I2C_Master_Seq_Transmit_IT(I2C_HandleTypeDef *h, uint16_t a, uint8_t *v, uint16_t n, uint32_t o)
{
  (void)h;
  i2cIslemSayisi++;
  if (i2cHataEnjekte) return HAL_ERROR;
  KONTROL(a == (0x10 << 1) && n == 3 && v[0] == 0x01 && v[1] == 0x02 && v[2] == 0x07 && o == I2C_FIRST_FRAME, "LiDAR okuma komutu");
  return HAL_OK;
}
HAL_StatusTypeDef HAL_I2C_Master_Seq_Receive_IT(I2C_HandleTypeDef *h, uint16_t a, uint8_t *v, uint16_t n, uint32_t o)
{
  (void)h;
  KONTROL(a == (0x10 << 1) && n == 7 && o == I2C_LAST_FRAME, "LiDAR okuma cercevesi");
  v[0] = 0x01; v[1] = 0x00; v[2] = (uint8_t)(lidarCm & 0xFF); v[3] = (uint8_t)(lidarCm >> 8);
  v[4] = 200; v[5] = 0; v[6] = 0x07;
  return HAL_OK;
}
HAL_I2C_StateTypeDef HAL_I2C_GetState(I2C_HandleTypeDef *h) { (void)h; return HAL_I2C_STATE_READY; }
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *h) { (void)h; return HAL_I2C_ERROR_NONE; }

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *h) { h->gState = HAL_UART_STATE_READY; h->RxState = HAL_UART_STATE_READY; uartH = h; return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *v, uint16_t n)
{
  if (h->RxState != HAL_UART_STATE_READY) return HAL_BUSY;
  KONTROL(n == 1, "UART alma tek bayt");
  rxHedef = v;
  h->RxState = HAL_UART_STATE_BUSY_RX;
  return HAL_OK;
}
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *h, const uint8_t *v, uint16_t n)
{
  if (h->gState != HAL_UART_STATE_READY) return HAL_BUSY;
  KONTROL(n > 0, "bos gonderim");
  for (uint16_t i = 0; i < n; i++)
  {
    char c = (char)v[i];
    if (ciktiUzunluk < sizeof(cikti) - 1) cikti[ciktiUzunluk++] = c;
    if (c == '\n')
    {
      satirTampon[satirUzunluk] = 0;
      if (satirUzunluk && satirTampon[satirUzunluk - 1] == '\r') satirTampon[satirUzunluk - 1] = 0;
      if (satirSayisi < 20000)
      {
        satirlar[satirSayisi].ms = (uint32_t)(simdiUs / 1000);
        strncpy(satirlar[satirSayisi].metin, satirTampon, 79);
        satirSayisi++;
      }
      satirUzunluk = 0;
    }
    else if (satirUzunluk < sizeof(satirTampon) - 1) satirTampon[satirUzunluk++] = c;
  }
  h->gState = HAL_UART_STATE_BUSY_TX;
  txBekliyor = 1;
  txBitisUs = simdiUs + (uint64_t)n * 87;
  return HAL_OK;
}

static void Gonder(const char *s)
{
  while (*s) { rxKuyruk[rxSon % sizeof(rxKuyruk)] = *s++; rxSon++; }
}

static int SatirVar(const char *onek, uint32_t t0, uint32_t t1)
{
  for (int i = 0; i < satirSayisi; i++)
    if (satirlar[i].ms >= t0 && satirlar[i].ms <= t1 && strncmp(satirlar[i].metin, onek, strlen(onek)) == 0) return 1;
  return 0;
}

static int SatirSay(const char *onek, uint32_t t0, uint32_t t1)
{
  int n = 0;
  for (int i = 0; i < satirSayisi; i++)
    if (satirlar[i].ms >= t0 && satirlar[i].ms <= t1 && strncmp(satirlar[i].metin, onek, strlen(onek)) == 0) n++;
  return n;
}

static const uint8_t tablo[8] = { 0x8, 0xA, 0x2, 0x6, 0x4, 0x5, 0x1, 0x9 };

static uint8_t Desen(int motor)
{
  if (motor == 0)
    return (uint8_t)(((mockGPIOB.ODR & GPIO_PIN_0) ? 8 : 0) | ((mockGPIOB.ODR & GPIO_PIN_1) ? 4 : 0)
                   | ((mockGPIOE.ODR & GPIO_PIN_7) ? 2 : 0) | ((mockGPIOE.ODR & GPIO_PIN_8) ? 1 : 0));
  return (uint8_t)(((mockGPIOB.ODR & GPIO_PIN_3) ? 8 : 0) | ((mockGPIOD.ODR & GPIO_PIN_7) ? 4 : 0)
                 | ((mockGPIOD.ODR & GPIO_PIN_5) ? 2 : 0) | ((mockGPIOD.ODR & GPIO_PIN_4) ? 1 : 0));
}

static int FazBul(uint8_t d)
{
  for (int i = 0; i < 8; i++) if (tablo[i] == d) return i;
  return -1;
}

static int elekFaz[2] = { 0, 0 };
static long elekKonum[2] = { 0, 0 };
static int fazHatasi = 0;
static int bosHatasi = 0;
static int lazerIhlal = 0;
static uint64_t ihlalBaslangicUs = 0;
#define LAZER_TEPKI_SINIRI_US 200
static uint32_t sonHedefMs = 0;
static int armVerildi = 0;
static uint32_t sonLazerIstekMs = 0;

static void Gozlemci(void)
{
  for (int m = 0; m < 2; m++)
  {
    uint8_t d = Desen(m);
    StepMotor_t *sm = m ? &tiltMotor : &panMotor;
    if (d == 0)
    {
      if (sm->etkin) bosHatasi++;
      continue;
    }
    int f = FazBul(d);
    if (f < 0) { fazHatasi++; continue; }
    int fark = (f - elekFaz[m] + 8) % 8;
    if (fark == 1) elekKonum[m]++;
    else if (fark == 7) elekKonum[m]--;
    else if (fark != 0) fazHatasi++;
    elekFaz[m] = f;
  }

  uint32_t ms = (uint32_t)(simdiUs / 1000);
  int ihlal = 0;
  if (mockTIM14.CCR1 > 0)
  {
    int basili = (mockGPIOA.ODR & GPIO_PIN_0) != 0;
    ihlal = basili || acilDurum || !armVerildi
        || abs((int)hedefX) > 15 || abs((int)hedefY) > 15
        || ms - sonHedefMs > 210 || ms - sonLazerIstekMs > 310
        || tiltMotor.konum < 0;
  }
  if (!ihlal) ihlalBaslangicUs = 0;
  else if (ihlalBaslangicUs == 0) ihlalBaslangicUs = simdiUs;
  else if (simdiUs - ihlalBaslangicUs > LAZER_TEPKI_SINIRI_US)
  {
    if (lazerIhlal < 3) printf("  ihlal t=%u ms: acil=%d arm=%d hx=%ld hy=%ld\n", ms, acilDurum, armVerildi, (long)hedefX, (long)hedefY);
    lazerIhlal++;
  }
  if (mockTIM13.CCR1 < 500 || mockTIM13.CCR1 > 2500) lazerIhlal += 1000;
}

static void Butona(int basili)
{
  if (basili) mockGPIOA.ODR |= GPIO_PIN_0; else mockGPIOA.ODR &= ~(uint32_t)GPIO_PIN_0;
  isrIcinde = 1;
  HAL_GPIO_EXTI_Callback(GPIO_PIN_0);
  isrIcinde = 0;
  Gozlemci();
}

static double panHedefAdim = 0, tiltHedefAdim = 0;
static int kameraAcik = 0;
static long panGecmis[40000], tiltGecmis[40000];
static int lazerIstegiGonder = 0;
static int lazerGucu = 80;
#define PX_ADIM (1920.0 / 70.0 * 0.225)

static void Senaryo(uint32_t ms);

static void ZamaniIlerlet(uint64_t us)
{
  uint64_t hedef = simdiUs + us;
  while (simdiUs < hedef)
  {
    simdiUs++;
    if (simdiUs % 1000 == 0)
    {
      uint32_t ms = (uint32_t)(simdiUs / 1000);
      panGecmis[ms] = panMotor.konum;
      tiltGecmis[ms] = tiltMotor.konum;
      Senaryo(ms);
      if (simdiUs >= bitisUs) longjmp(bitis, 1);
    }
    if (primask || isrIcinde) continue;
    isrIcinde = 1;
    if (tim6Aktif && simdiUs % 100 == 0)
    {
      HAL_TIM_PeriodElapsedCallback(&htim6);
      Gozlemci();
    }
    if (txBekliyor && simdiUs >= txBitisUs)
    {
      txBekliyor = 0;
      uartH->gState = HAL_UART_STATE_READY;
      HAL_UART_TxCpltCallback(uartH);
    }
    if (rxHedef && rxBas != rxSon && simdiUs >= rxSonrakiUs)
    {
      uint8_t *h = rxHedef;
      rxHedef = NULL;
      *h = (uint8_t)rxKuyruk[rxBas % sizeof(rxKuyruk)];
      rxBas++;
      uartH->RxState = HAL_UART_STATE_READY;
      rxSonrakiUs = simdiUs + 87;
      HAL_UART_RxCpltCallback(uartH);
    }
    isrIcinde = 0;
  }
}

uint32_t HAL_GetTick(void)
{
  if (!isrIcinde) ZamaniIlerlet(15);
  return (uint32_t)(simdiUs / 1000);
}

static void KameraKaresi(uint32_t ms)
{
  uint32_t eski = ms >= 100 ? ms - 100 : 0;
  double hedefP = panHedefAdim, hedefT = tiltHedefAdim;
  int ex = (int)lround((hedefP - panGecmis[eski]) * PX_ADIM);
  int ey = (int)lround(-(hedefT - tiltGecmis[eski]) * PX_ADIM);
  char s[48];
  snprintf(s, sizeof(s), "$HEDEF,%d,%d\n", ex, ey);
  Gonder(s);
  if (!acilDurum) sonHedefMs = ms;
}

static int acilisSenaryosu = 0;

static void AcilisSenaryosu(uint32_t ms)
{
  if (ms == 100)
  {
    KONTROL(acilDurum && mod == MOD_ACIL, "buton basili acilista acil mod");
    KONTROL(Desen(0) == 0 && Desen(1) == 0 && !panMotor.etkin && !tiltMotor.etkin, "buton basili acilista bobinler bos");
    KONTROL(SatirVar("$ACIL,AKTIF", 0, 100), "acilista acil bildirimi");
    Gonder("$ARM\n$HEDEF,0,0\n$LAZER,100\n");
  }
  if (ms == 200)
  {
    KONTROL(SatirVar("$NACK,ARM,ACIL", 100, 200) && mockTIM14.CCR1 == 0, "acil durumda ARM reddedildi, lazer kapali");
    Butona(0);
    Gonder("$RESET_OK\n");
  }
  if (ms == 300)
  {
    KONTROL(!acilDurum && panMotor.etkin && Desen(0) == tablo[0], "reset sonrasi bobinler faz 0'da enerjili");
  }
}

static void Senaryo(uint32_t ms)
{
  if (acilisSenaryosu) { AcilisSenaryosu(ms); return; }
  if (kameraAcik && ms % 33 == 0) KameraKaresi(ms);
  if (lazerIstegiGonder && ms % 100 == 0)
  {
    char s[24];
    snprintf(s, sizeof(s), "$LAZER,%d\n", lazerGucu);
    Gonder(s);
    if (!acilDurum) sonLazerIstekMs = ms;
  }

  switch (ms)
  {
    case 50:
      KONTROL(SatirVar("$HAZIR,LIDAR_OK", 0, 50), "acilis mesaji");
      KONTROL(mod == MOD_BEKLEME && panMotor.etkin && tiltMotor.etkin, "acilista bekleme modu, motorlar etkin");
      KONTROL(mockTIM13.CCR1 >= 500 && mockTIM14.CCR1 == 0, "acilista lazer kapali");
      KONTROL((mockGPIOE.ODR & GPIO_PIN_3) != 0, "MEMS CS yuksek");
      break;
    case 200:
      printf("[200 ms] Kamera acildi, hedef pan=150 tilt=40 adim\n");
      panHedefAdim = 150; tiltHedefAdim = 40; kameraAcik = 1;
      break;
    case 260:
      KONTROL(mod == MOD_TAKIP, "HEDEF ile takip moduna gecis");
      break;
    case 2500:
      printf("         pan=%ld tilt=%ld\n", (long)panMotor.konum, (long)tiltMotor.konum);
      KONTROL(labs(panMotor.konum - 150) <= 2, "pan hedefe yerlesti");
      KONTROL(labs(tiltMotor.konum - 40) <= 2, "tilt hedefe yerlesti (yon isareti dogru)");
      KONTROL(mockTIM14.CCR1 == 0, "ARM olmadan lazer kapali");
      break;
    case 2600:
      printf("[2600 ms] $LAZER istekleri ARM olmadan basliyor\n");
      lazerIstegiGonder = 1;
      break;
    case 2900:
      KONTROL(mockTIM14.CCR1 == 0, "ARM olmadan LAZER istegi lazeri acmamali");
      Gonder("$ARM\n"); armVerildi = 1;
      break;
    case 3100:
      KONTROL(SatirVar("$ACK,ARM", 2900, 3100), "ARM onayi");
      KONTROL(mockTIM14.CCR1 == 800, "hedef merkezde, ARM var: lazer %80");
      KONTROL((mockGPIOD.ODR & GPIO_PIN_13) != 0, "lazer LED'i yanik");
      break;
    case 3500:
      lazerIstegiGonder = 0;
      break;
    case 3850:
      KONTROL(mockTIM14.CCR1 == 0, "LAZER istegi kesilince 300 ms icinde lazer kapanmali");
      lazerIstegiGonder = 1;
      break;
    case 4000:
      printf("[4000 ms] Hedef pan=-100'e sicradi (lazer istekleri devam ediyor)\n");
      panHedefAdim = -100;
      break;
    case 4300:
      KONTROL(mockTIM14.CCR1 == 0, "hedef merkezden uzakken lazer kapali");
      break;
    case 5400:
      printf("         pan=%ld tilt=%ld\n", (long)panMotor.konum, (long)tiltMotor.konum);
      KONTROL(labs(panMotor.konum + 100) <= 2, "pan yeni hedefe yerlesti");
      KONTROL(mockTIM14.CCR1 == 800, "yeniden merkezde, lazer acik");
      printf("[5500 ms] Acil durdurma butonuna basiliyor\n");
      break;
    case 5500:
      Butona(1);
      KONTROL(acilDurum && mod == MOD_ACIL, "acil moda gecis");
      KONTROL(mockTIM14.CCR1 == 0, "acil durumda lazer aninda kapali");
      KONTROL(Desen(0) == 0 && Desen(1) == 0, "acil durumda bobinler aninda bos");
      KONTROL((mockGPIOD.ODR & GPIO_PIN_14) != 0, "acil LED'i yanik");
      break;
    case 5600:
      KONTROL(SatirVar("$ACIL,AKTIF", 5500, 5600), "acil durum bildirimi");
      KONTROL(SatirVar("$NACK,HEDEF,ACIL", 5500, 5600), "acil durumda HEDEF reddediliyor");
      KONTROL(Desen(0) == 0 && Desen(1) == 0 && mockTIM14.CCR1 == 0, "acil durumda cikislar kapali kaliyor");
      break;
    case 5800:
      Gonder("$RESET_OK\n");
      break;
    case 5900:
      KONTROL(SatirVar("$NACK,RESET_OK", 5800, 5900), "buton basiliyken RESET_OK reddedilmeli");
      KONTROL(acilDurum, "hala acil durumda");
      Butona(0);
      break;
    case 6000:
      KONTROL(acilDurum, "buton birakilinca kendiliginden cikmamali");
      armVerildi = 0;
      Gonder("$RESET_OK\n");
      break;
    case 6100:
      KONTROL(SatirVar("$ACK,RESET_OK", 6000, 6100), "RESET_OK kabul");
      KONTROL(!acilDurum && panMotor.etkin && tiltMotor.etkin, "acil durumdan cikis");
      break;
    case 6800:
      KONTROL(mod == MOD_TAKIP, "reset sonrasi takibe donus");
      KONTROL(mockTIM14.CCR1 == 0, "reset sonrasi ARM yeniden gerekli");
      lazerIstegiGonder = 0;
      break;
    case 7000:
      printf("[7000 ms] Kamera kapandi (hedef kayip)\n");
      kameraAcik = 0;
      break;
    case 7400:
      KONTROL(panMotor.hiz == 0 && tiltMotor.hiz == 0, "hedef kaybinda motorlar durdu");
      KONTROL(mod == MOD_TAKIP, "3 s dolmadan takip modunda bekliyor");
      break;
    case 10300:
      KONTROL(mod == MOD_EVE_DONUS || mod == MOD_BEKLEME, "3 s sonra eve donus");
      break;
    case 13000:
      printf("         pan=%ld tilt=%ld mod=%d\n", (long)panMotor.konum, (long)tiltMotor.konum, (int)mod);
      KONTROL(panMotor.konum == 0 && tiltMotor.konum == 0 && mod == MOD_BEKLEME, "eve donus tamamlandi");
      KONTROL(panMotor.hiz == 0 && tiltMotor.hiz == 0, "evde motorlar duruyor");
      Gonder("$ODAK,5500\n");
      break;
    case 13100:
    {
      uint16_t bek = Odak_ServoDarbeUs(Odak_ServoAcisi(Odak_Mercek2Konumu(5500.0f)));
      printf("[13100 ms] ODAK 5500 mm: servo %u us (beklenen %u)\n", (unsigned)mockTIM13.CCR1, bek);
      KONTROL(SatirVar("$ACK,ODAK", 13000, 13100), "ODAK onayi");
      KONTROL(mockTIM13.CCR1 == bek, "sabit odak servo darbesi");
      Gonder("$ODAK,0\n");
      lidarCm = 560;
      break;
    }
    case 14500:
    {
      uint16_t bek = Odak_ServoDarbeUs(Odak_ServoAcisi(Odak_Mercek2Konumu(5600.0f)));
      printf("[14500 ms] LiDAR 560 cm: servo %u us (beklenen %u)\n", (unsigned)mockTIM13.CCR1, bek);
      KONTROL(abs((int)mockTIM13.CCR1 - (int)bek) <= 2, "otomatik odak LiDAR'i izliyor");
      KONTROL(lidarDurum == 1 && lidarMesafeCm == 560, "LiDAR okumasi");
      i2cHataEnjekte = 1;
      break;
    }
    case 14700:
    {
      KONTROL(lidar.gecerli == 0 && lidar.hataSayaci >= 5, "I2C hatasi algilandi");
      i2cHataEnjekte = 0;
      break;
    }
    case 14800:
      KONTROL(lidar.gecerli == 1, "I2C hatasindan sonra toparlandi");
      Gonder("cop veri\n$HEDEF,abc,1\n$BILINMEYEN\n");
      Gonder("$HEDEF,3,4*00\n");
      Gonder("$AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n");
      Gonder("$LAZER,150\n$ODAK,50\n");
      break;
    case 15200:
      KONTROL(SatirSay("$NACK,GECERSIZ", 14800, 15200) == 5, "5 bozuk mesaj reddedildi");
      KONTROL(SatirVar("$NACK,LAZER", 14800, 15200) && SatirVar("$NACK,ODAK", 14800, 15200), "aralik disi degerler reddedildi");
      Gonder("$DUR\n");
      break;
    case 15300:
      KONTROL(SatirVar("$ACK,DUR", 15200, 15300), "bozuk verilerden sonra komut alinabiliyor");
      uartH->RxState = HAL_UART_STATE_READY;
      rxHedef = NULL;
      HAL_UART_ErrorCallback(uartH);
      Gonder("$EV\n");
      break;
    case 15400:
      KONTROL(SatirVar("$ACK,EV", 15300, 15400), "UART tasma hatasindan sonra alma yeniden basladi");
      printf("[15500 ms] Hedef eksen sinirinin otesinde (pan=1000, tilt=-300)\n");
      break;
    case 15500:
      panHedefAdim = 1000; tiltHedefAdim = -300; kameraAcik = 1;
      break;
    case 19000:
      printf("         pan=%ld tilt=%ld\n", (long)panMotor.konum, (long)tiltMotor.konum);
      KONTROL(panMotor.konum == PAN_MAX_ADIM && tiltMotor.konum == TILT_MIN_ADIM, "yazilimsal eksen sinirlari");
      kameraAcik = 0;
      break;
    case 19100:
      Gonder("$DUR\n");
      break;
  }
}

int main(int argc, char **argv)
{
  (void)argv;
  acilisSenaryosu = argc > 1;
  bitisUs = acilisSenaryosu ? 400ULL * 1000 : 19500ULL * 1000;
  if (acilisSenaryosu) mockGPIOA.ODR |= GPIO_PIN_0;
  printf(acilisSenaryosu ? "Entegrasyon testi: buton basiliyken acilis\n" : "Entegrasyon testi: main.c sahte HAL ile calistiriliyor\n");
  if (setjmp(bitis) == 0)
  {
    firmware_main();
  }

  uint32_t s = (uint32_t)(simdiUs / 1000);
  int telemetri = SatirSay("$DURUM", 1000, 11000);
  printf("[son] telemetri 10 s'de %d satir, I2C islem %u\n", telemetri, (unsigned)i2cIslemSayisi);
  if (!acilisSenaryosu) KONTROL(telemetri >= 95 && telemetri <= 101, "telemetri 10 Hz");
  KONTROL(fazHatasi == 0, "bobin dizisinde atlama yok (her degisim tek yarim adim)");
  KONTROL(bosHatasi == 0, "bobinler yalnizca acil durumda bos");
  if (!acilisSenaryosu) KONTROL(elekKonum[0] == panMotor.konum && elekKonum[1] == tiltMotor.konum, "pinlerden sayilan adim = yazilim konumu");
  KONTROL(lazerIhlal == 0, "lazer hicbir anda guvenlik kosullarini ihlal etmedi");
  printf("  elektriksel konum pan=%ld tilt=%ld, yazilim pan=%ld tilt=%ld\n",
         elekKonum[0], elekKonum[1], (long)panMotor.konum, (long)tiltMotor.konum);
  (void)s;
  printf(hata ? "\n%d/%d KONTROL BASARISIZ\n" : "\nTUM KONTROLLER GECTI (%d/%d)\n", hata ? hata : kontrolSayisi, kontrolSayisi);
  return hata != 0;
}
