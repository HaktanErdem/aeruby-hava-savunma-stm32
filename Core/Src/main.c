/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "komut.h"
#include "pid.h"
#include "odak.h"
#include "step_motor.h"
#include "lidar.h"
#include "seri_port.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    MOD_BEKLEME = 0,
    MOD_TAKIP,
    MOD_EVE_DONUS,
    MOD_ACIL
} SistemModu;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define KONTROL_PERIYOT_MS       10
#define LIDAR_PERIYOT_MS         20
#define TELEMETRI_PERIYOT_MS     100
#define LED_PERIYOT_MS           500

#define HEDEF_ZAMAN_ASIMI_MS     200
#define KAYIP_EVE_DONUS_MS       3000
#define LAZER_ZAMAN_ASIMI_MS     300

#define OLU_BOLGE_PIKSEL         5
#define LAZER_HATA_ESIGI_PIKSEL  15

#define TAKIP_KP                 0.6f
#define TAKIP_KI                 0.6f
#define TAKIP_KD                 0.0f
#define TAKIP_MAKS_HIZ           1200.0f
#define TAKIP_INTEGRAL_SINIRI    500.0f
#define TAKIP_INTEGRAL_PENCERE   60.0f

#define MAKS_IVME                4000.0f
#define EV_KP                    4.0f
#define EV_MAKS_HIZ              600.0f
#define EV_MIN_HIZ               30.0f

#define PAN_YON                  1
#define TILT_YON                 (-1)
#define PAN_MIN_ADIM             (-750)
#define PAN_MAX_ADIM             750
#define TILT_MIN_ADIM            (-100)
#define TILT_MAX_ADIM            200
#define LAZER_TILT_MIN_ADIM      0

#define LIDAR_OFSET_MM           0.0f
#define LIDAR_FILTRE_KATSAYI     0.2f
#define ODAK_MIN_MM              300
#define ODAK_MAX_MM              12000

#define ACIL_AKTIF_SEVIYE        GPIO_PIN_SET
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim6;
TIM_HandleTypeDef htim13;
TIM_HandleTypeDef htim14;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
StepMotor_t panMotor;
StepMotor_t tiltMotor;
Lidar_t lidar;
PID_t panPid;
PID_t tiltPid;
KomutAyirici_t ayirici;

volatile SistemModu mod = MOD_BEKLEME;
volatile uint8_t acilDurum = 0;
volatile uint8_t acilBildirimBekliyor = 0;

uint8_t lazerHazir = 0;
uint8_t lazerIstekGuc = 0;
uint32_t lazerIstekZamani = 0;

int32_t hedefX = 0;
int32_t hedefY = 0;
uint32_t hedefZamani = 0;
uint8_t hedefIlk = 1;
float panHedefHiz = 0.0f;
float tiltHedefHiz = 0.0f;
float panHiz = 0.0f;
float tiltHiz = 0.0f;

uint32_t sabitOdakMm = 0;
float filtreliMesafeMm = 0.0f;
uint8_t filtreBasladi = 0;

volatile uint8_t lidarDurum = 0;
volatile uint16_t lidarMesafeCm = 0;
volatile float mercekKonumu = ODAK_MERCEK2_MAX_MM;
volatile float servoAcisi = 0.0f;
volatile uint8_t lazerCikis = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM13_Init(void);
static void MX_TIM14_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static uint8_t AcilButonBasili(void);
static void AcilDurumaGec(void);
static void AcilDurumdanCik(void);
static void ModDegistir(SistemModu yeniMod);
static void LazerYaz(uint8_t guc);
static void LazerGuncelle(void);
static void KomutIsle(const Komut_t *komut);
static void KontrolDongusu(float dt);
static void OdakGuncelle(void);
static void TelemetriGonder(void);
static float Sinirla(float deger, float sinir);
static int32_t Mutlak(int32_t deger);
static float Rampa(float mevcut, float hedef, float dt);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static float Sinirla(float deger, float sinir)
{
  if (deger > sinir) return sinir;
  if (deger < -sinir) return -sinir;
  return deger;
}

static int32_t Mutlak(int32_t deger)
{
  return (deger < 0) ? -deger : deger;
}

static float Rampa(float mevcut, float hedef, float dt)
{
  float fark = hedef - mevcut;
  float adim = MAKS_IVME * dt;

  if (fark > adim) return mevcut + adim;
  if (fark < -adim) return mevcut - adim;
  return hedef;
}

static uint8_t AcilButonBasili(void)
{
  return HAL_GPIO_ReadPin(ACIL_GPIO_Port, ACIL_Pin) == ACIL_AKTIF_SEVIYE;
}

static void AcilDurumaGec(void)
{
  acilDurum = 1;
  StepMotor_Serbest(&panMotor);
  StepMotor_Serbest(&tiltMotor);
  __HAL_TIM_SET_COMPARE(&htim14, TIM_CHANNEL_1, 0);
  HAL_GPIO_WritePin(LED_LAZER_GPIO_Port, LED_LAZER_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_ACIL_GPIO_Port, LED_ACIL_Pin, GPIO_PIN_SET);
  lazerCikis = 0;
  lazerHazir = 0;
  mod = MOD_ACIL;
  acilBildirimBekliyor = 1;
}

static void AcilDurumdanCik(void)
{
  uint32_t primask = __get_PRIMASK();

  __disable_irq();
  if (!AcilButonBasili())
  {
    acilDurum = 0;
    mod = MOD_BEKLEME;
    panHiz = tiltHiz = 0.0f;
    panHedefHiz = tiltHedefHiz = 0.0f;
    lazerIstekGuc = 0;
    hedefIlk = 1;
    PID_Sifirla(&panPid);
    PID_Sifirla(&tiltPid);
    StepMotor_Etkinlestir(&panMotor);
    StepMotor_Etkinlestir(&tiltMotor);
    HAL_GPIO_WritePin(LED_ACIL_GPIO_Port, LED_ACIL_Pin, GPIO_PIN_RESET);
  }
  __set_PRIMASK(primask);
}

static void ModDegistir(SistemModu yeniMod)
{
  uint32_t primask = __get_PRIMASK();

  __disable_irq();
  if (!acilDurum)
  {
    mod = yeniMod;
  }
  __set_PRIMASK(primask);
}

static void LazerYaz(uint8_t guc)
{
  uint32_t primask = __get_PRIMASK();
  uint32_t karsilastirma;

  if (guc > 100) guc = 100;

  __disable_irq();
  if (acilDurum) guc = 0;
  karsilastirma = (uint32_t)guc * (__HAL_TIM_GET_AUTORELOAD(&htim14) + 1U) / 100U;
  __HAL_TIM_SET_COMPARE(&htim14, TIM_CHANNEL_1, karsilastirma);
  HAL_GPIO_WritePin(LED_LAZER_GPIO_Port, LED_LAZER_Pin, guc ? GPIO_PIN_SET : GPIO_PIN_RESET);
  lazerCikis = guc;
  __set_PRIMASK(primask);
}

static void LazerGuncelle(void)
{
  uint32_t simdi = HAL_GetTick();
  uint8_t izin = 0;

  if (lazerHazir
      && mod == MOD_TAKIP
      && lazerIstekGuc > 0
      && simdi - lazerIstekZamani < LAZER_ZAMAN_ASIMI_MS
      && simdi - hedefZamani < HEDEF_ZAMAN_ASIMI_MS
      && Mutlak(hedefX) <= LAZER_HATA_ESIGI_PIKSEL
      && Mutlak(hedefY) <= LAZER_HATA_ESIGI_PIKSEL
      && tiltMotor.konum >= LAZER_TILT_MIN_ADIM)
  {
    izin = 1;
  }

  LazerYaz(izin ? lazerIstekGuc : 0);
}

static void KomutIsle(const Komut_t *komut)
{
  char cevap[48];
  uint32_t simdi = HAL_GetTick();

  if (komut->tip == KOMUT_GECERSIZ)
  {
    SeriPort_Yaz("$NACK,GECERSIZ\r\n");
    return;
  }

  if (acilDurum && komut->tip != KOMUT_RESET_OK)
  {
    snprintf(cevap, sizeof(cevap), "$NACK,%s,ACIL\r\n", Komut_Isim(komut->tip));
    SeriPort_Yaz(cevap);
    return;
  }

  switch (komut->tip)
  {
    case KOMUT_HEDEF:
    {
      float dt = (simdi - hedefZamani) / 1000.0f;

      if (hedefIlk || simdi - hedefZamani > HEDEF_ZAMAN_ASIMI_MS)
      {
        PID_Sifirla(&panPid);
        PID_Sifirla(&tiltPid);
        dt = 0.033f;
      }
      if (dt < 0.001f) dt = 0.001f;
      hedefIlk = 0;
      hedefX = komut->arguman[0];
      hedefY = komut->arguman[1];
      hedefZamani = simdi;

      panHedefHiz = PAN_YON * PID_Hesapla(&panPid,
                    (Mutlak(hedefX) <= OLU_BOLGE_PIKSEL) ? 0.0f : (float)hedefX, dt);
      tiltHedefHiz = TILT_YON * PID_Hesapla(&tiltPid,
                    (Mutlak(hedefY) <= OLU_BOLGE_PIKSEL) ? 0.0f : (float)hedefY, dt);

      ModDegistir(MOD_TAKIP);
      return;
    }

    case KOMUT_KAYIP:
      hedefZamani = simdi - HEDEF_ZAMAN_ASIMI_MS;
      break;

    case KOMUT_LAZER:
      if (komut->arguman[0] < 0 || komut->arguman[0] > 100)
      {
        SeriPort_Yaz("$NACK,LAZER\r\n");
        return;
      }
      lazerIstekGuc = (uint8_t)komut->arguman[0];
      lazerIstekZamani = simdi;
      return;

    case KOMUT_ARM:
      lazerHazir = 1;
      break;

    case KOMUT_DISARM:
      lazerHazir = 0;
      LazerYaz(0);
      break;

    case KOMUT_ODAK:
      if (komut->arguman[0] != 0
          && (komut->arguman[0] < ODAK_MIN_MM || komut->arguman[0] > ODAK_MAX_MM))
      {
        SeriPort_Yaz("$NACK,ODAK\r\n");
        return;
      }
      sabitOdakMm = (uint32_t)komut->arguman[0];
      break;

    case KOMUT_EV:
      ModDegistir(MOD_EVE_DONUS);
      break;

    case KOMUT_DUR:
      ModDegistir(MOD_BEKLEME);
      lazerIstekGuc = 0;
      LazerYaz(0);
      panHiz = tiltHiz = 0.0f;
      StepMotor_HizAyarla(&panMotor, 0);
      StepMotor_HizAyarla(&tiltMotor, 0);
      break;

    case KOMUT_RESET_OK:
      if (!acilDurum || AcilButonBasili())
      {
        SeriPort_Yaz("$NACK,RESET_OK\r\n");
        return;
      }
      AcilDurumdanCik();
      if (acilDurum)
      {
        SeriPort_Yaz("$NACK,RESET_OK\r\n");
        return;
      }
      break;

    default:
      return;
  }

  snprintf(cevap, sizeof(cevap), "$ACK,%s\r\n", Komut_Isim(komut->tip));
  SeriPort_Yaz(cevap);
}

static void KontrolDongusu(float dt)
{
  uint32_t simdi = HAL_GetTick();
  float panHedef = 0.0f;
  float tiltHedef = 0.0f;

  if (acilDurum) return;

  if (mod == MOD_TAKIP)
  {
    uint32_t gecen = simdi - hedefZamani;

    if (gecen < HEDEF_ZAMAN_ASIMI_MS)
    {
      panHedef = panHedefHiz;
      tiltHedef = tiltHedefHiz;
    }
    else if (gecen > KAYIP_EVE_DONUS_MS)
    {
      ModDegistir(MOD_EVE_DONUS);
    }
  }

  if (mod == MOD_EVE_DONUS)
  {
    int32_t panKonum = panMotor.konum;
    int32_t tiltKonum = tiltMotor.konum;

    if (panKonum != 0)
    {
      panHedef = Sinirla(-EV_KP * (float)panKonum, EV_MAKS_HIZ);
      if (panHedef > 0.0f && panHedef < EV_MIN_HIZ) panHedef = EV_MIN_HIZ;
      if (panHedef < 0.0f && panHedef > -EV_MIN_HIZ) panHedef = -EV_MIN_HIZ;
    }
    else
    {
      panHiz = 0.0f;
    }

    if (tiltKonum != 0)
    {
      tiltHedef = Sinirla(-EV_KP * (float)tiltKonum, EV_MAKS_HIZ);
      if (tiltHedef > 0.0f && tiltHedef < EV_MIN_HIZ) tiltHedef = EV_MIN_HIZ;
      if (tiltHedef < 0.0f && tiltHedef > -EV_MIN_HIZ) tiltHedef = -EV_MIN_HIZ;
    }
    else
    {
      tiltHiz = 0.0f;
    }

    if (panKonum == 0 && tiltKonum == 0)
    {
      ModDegistir(MOD_BEKLEME);
    }
  }

  panHiz = Rampa(panHiz, panHedef, dt);
  tiltHiz = Rampa(tiltHiz, tiltHedef, dt);
  StepMotor_HizAyarla(&panMotor, (int32_t)panHiz);
  StepMotor_HizAyarla(&tiltMotor, (int32_t)tiltHiz);
}

static void OdakGuncelle(void)
{
  float mesafeMm;

  if (lidar.gecerli)
  {
    float olcum = lidar.mesafeCm * 10.0f + LIDAR_OFSET_MM;

    if (!filtreBasladi)
    {
      filtreliMesafeMm = olcum;
      filtreBasladi = 1;
    }
    else
    {
      filtreliMesafeMm += LIDAR_FILTRE_KATSAYI * (olcum - filtreliMesafeMm);
    }
  }

  if (sabitOdakMm > 0)
  {
    mesafeMm = (float)sabitOdakMm;
  }
  else if (filtreBasladi)
  {
    mesafeMm = filtreliMesafeMm;
  }
  else
  {
    return;
  }

  mercekKonumu = Odak_Mercek2Konumu(mesafeMm);
  servoAcisi = Odak_ServoAcisi(mercekKonumu);
  __HAL_TIM_SET_COMPARE(&htim13, TIM_CHANNEL_1, Odak_ServoDarbeUs(servoAcisi));
}

static void TelemetriGonder(void)
{
  char satir[80];

  snprintf(satir, sizeof(satir), "$DURUM,%d,%u,%ld,%ld,%d,%u,%u\r\n",
           (int)mod,
           lidar.gecerli ? (unsigned)lidar.mesafeCm : 0U,
           (long)panMotor.konum,
           (long)tiltMotor.konum,
           (int)(servoAcisi + 0.5f),
           (unsigned)lazerCikis,
           (unsigned)acilDurum);
  SeriPort_Yaz(satir);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  uint32_t kontrolZamani;
  uint32_t lidarZamani;
  uint32_t telemetriZamani;
  uint32_t ledZamani;
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM6_Init();
  MX_TIM13_Init();
  MX_TIM14_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  StepMotor_Baslat(&panMotor,
                   MOTOR1_IN1_GPIO_Port, MOTOR1_IN1_Pin,
                   MOTOR1_IN2_GPIO_Port, MOTOR1_IN2_Pin,
                   MOTOR1_IN3_GPIO_Port, MOTOR1_IN3_Pin,
                   MOTOR1_IN4_GPIO_Port, MOTOR1_IN4_Pin,
                   PAN_MIN_ADIM, PAN_MAX_ADIM);
  StepMotor_Baslat(&tiltMotor,
                   MOTOR2_IN1_GPIO_Port, MOTOR2_IN1_Pin,
                   MOTOR2_IN2_GPIO_Port, MOTOR2_IN2_Pin,
                   MOTOR2_IN3_GPIO_Port, MOTOR2_IN3_Pin,
                   MOTOR2_IN4_GPIO_Port, MOTOR2_IN4_Pin,
                   TILT_MIN_ADIM, TILT_MAX_ADIM);

  PID_Baslat(&panPid, TAKIP_KP, TAKIP_KI, TAKIP_KD,
             TAKIP_MAKS_HIZ, TAKIP_INTEGRAL_SINIRI, TAKIP_INTEGRAL_PENCERE);
  PID_Baslat(&tiltPid, TAKIP_KP, TAKIP_KI, TAKIP_KD,
             TAKIP_MAKS_HIZ, TAKIP_INTEGRAL_SINIRI, TAKIP_INTEGRAL_PENCERE);
  KomutAyirici_Baslat(&ayirici);

  lidarDurum = Lidar_Baslat(&lidar, &hi2c1);

  __HAL_TIM_SET_COMPARE(&htim14, TIM_CHANNEL_1, 0);
  __HAL_TIM_SET_COMPARE(&htim13, TIM_CHANNEL_1, Odak_ServoDarbeUs(0.0f));
  HAL_TIM_PWM_Start(&htim14, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim13, TIM_CHANNEL_1);

  SeriPort_Baslat(&huart2);
  HAL_TIM_Base_Start_IT(&htim6);

  if (AcilButonBasili())
  {
    AcilDurumaGec();
  }
  else
  {
    StepMotor_Etkinlestir(&panMotor);
    StepMotor_Etkinlestir(&tiltMotor);
  }

  SeriPort_Yaz(lidarDurum ? "$HAZIR,LIDAR_OK\r\n" : "$HAZIR,LIDAR_YOK\r\n");

  kontrolZamani = lidarZamani = telemetriZamani = ledZamani = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint8_t bayt;
    Komut_t komut;
    uint32_t simdi;

    while (SeriPort_BaytAl(&bayt))
    {
      if (KomutAyirici_Bayt(&ayirici, bayt, &komut))
      {
        KomutIsle(&komut);
        LazerGuncelle();
      }
    }

    if (!acilDurum && AcilButonBasili())
    {
      AcilDurumaGec();
    }

    if (acilBildirimBekliyor)
    {
      acilBildirimBekliyor = 0;
      SeriPort_Yaz("$ACIL,AKTIF\r\n");
    }

    simdi = HAL_GetTick();

    if (simdi - kontrolZamani >= KONTROL_PERIYOT_MS)
    {
      float dt = (simdi - kontrolZamani) / 1000.0f;
      kontrolZamani = simdi;
      KontrolDongusu(dt);
      LazerGuncelle();
    }

    if (simdi - lidarZamani >= LIDAR_PERIYOT_MS)
    {
      lidarZamani = simdi;
      lidarDurum = Lidar_Oku(&lidar);
      lidarMesafeCm = lidar.mesafeCm;
      OdakGuncelle();
    }

    if (simdi - telemetriZamani >= TELEMETRI_PERIYOT_MS)
    {
      telemetriZamani = simdi;
      TelemetriGonder();
    }

    if (simdi - ledZamani >= LED_PERIYOT_MS)
    {
      ledZamani = simdi;
      HAL_GPIO_TogglePin(LED_DURUM_GPIO_Port, LED_DURUM_Pin);
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 83;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 99;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */

  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief TIM13 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM13_Init(void)
{

  /* USER CODE BEGIN TIM13_Init 0 */

  /* USER CODE END TIM13_Init 0 */

  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM13_Init 1 */

  /* USER CODE END TIM13_Init 1 */
  htim13.Instance = TIM13;
  htim13.Init.Prescaler = 83;
  htim13.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim13.Init.Period = 19999;
  htim13.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim13.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim13) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim13) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim13, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM13_Init 2 */

  /* USER CODE END TIM13_Init 2 */
  HAL_TIM_MspPostInit(&htim13);

}

/**
  * @brief TIM14 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM14_Init(void)
{

  /* USER CODE BEGIN TIM14_Init 0 */

  /* USER CODE END TIM14_Init 0 */

  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM14_Init 1 */

  /* USER CODE END TIM14_Init 1 */
  htim14.Instance = TIM14;
  htim14.Init.Prescaler = 83;
  htim14.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim14.Init.Period = 999;
  htim14.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim14.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim14) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim14) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim14, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM14_Init 2 */

  /* USER CODE END TIM14_Init 2 */
  HAL_TIM_MspPostInit(&htim14);

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(MEMS_CS_GPIO_Port, MEMS_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, MOTOR1_IN1_Pin|MOTOR1_IN2_Pin|MOTOR2_IN1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, MOTOR1_IN3_Pin|MOTOR1_IN4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, LED_LAZER_Pin|LED_ACIL_Pin|LED_DURUM_Pin|MOTOR2_IN4_Pin
                          |MOTOR2_IN3_Pin|MOTOR2_IN2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : MEMS_CS_Pin MOTOR1_IN3_Pin MOTOR1_IN4_Pin */
  GPIO_InitStruct.Pin = MEMS_CS_Pin|MOTOR1_IN3_Pin|MOTOR1_IN4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : ACIL_Pin */
  GPIO_InitStruct.Pin = ACIL_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(ACIL_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : MOTOR1_IN1_Pin MOTOR1_IN2_Pin MOTOR2_IN1_Pin */
  GPIO_InitStruct.Pin = MOTOR1_IN1_Pin|MOTOR1_IN2_Pin|MOTOR2_IN1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : LED_LAZER_Pin LED_ACIL_Pin LED_DURUM_Pin MOTOR2_IN4_Pin
                           MOTOR2_IN3_Pin MOTOR2_IN2_Pin */
  GPIO_InitStruct.Pin = LED_LAZER_Pin|LED_ACIL_Pin|LED_DURUM_Pin|MOTOR2_IN4_Pin
                          |MOTOR2_IN3_Pin|MOTOR2_IN2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == ACIL_Pin && AcilButonBasili())
  {
    AcilDurumaGec();
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM6)
  {
    StepMotor_Tick(&panMotor);
    StepMotor_Tick(&tiltMotor);
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  SeriPort_RxTamamlandi(huart);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  SeriPort_TxTamamlandi(huart);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  SeriPort_Hata(huart);
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  TIM14->CCR1 = 0;
  GPIOB->BSRR = ((uint32_t)(MOTOR1_IN1_Pin|MOTOR1_IN2_Pin|MOTOR2_IN1_Pin)) << 16;
  GPIOE->BSRR = ((uint32_t)(MOTOR1_IN3_Pin|MOTOR1_IN4_Pin)) << 16;
  GPIOD->BSRR = ((uint32_t)(MOTOR2_IN2_Pin|MOTOR2_IN3_Pin|MOTOR2_IN4_Pin)) << 16;
  GPIOD->BSRR = LED_ACIL_Pin;
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
