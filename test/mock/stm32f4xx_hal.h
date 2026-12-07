#ifndef MOCK_STM32F4XX_HAL_H
#define MOCK_STM32F4XX_HAL_H

#include <stdint.h>
#include <stddef.h>

typedef enum { HAL_OK = 0, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
typedef enum { EXTI0_IRQn = 6 } IRQn_Type;

typedef struct { volatile uint32_t ODR; volatile uint32_t BSRR; } GPIO_TypeDef;
typedef struct { volatile uint32_t CCR1; volatile uint32_t ARR; } TIM_TypeDef;
typedef struct { uint32_t yok; } I2C_TypeDef;
typedef struct { uint32_t yok; } USART_TypeDef;

extern GPIO_TypeDef mockGPIOA, mockGPIOB, mockGPIOD, mockGPIOE;
extern TIM_TypeDef mockTIM6, mockTIM13, mockTIM14;
extern I2C_TypeDef mockI2C1;
extern USART_TypeDef mockUSART2;

#define GPIOA (&mockGPIOA)
#define GPIOB (&mockGPIOB)
#define GPIOD (&mockGPIOD)
#define GPIOE (&mockGPIOE)
#define TIM6  (&mockTIM6)
#define TIM13 (&mockTIM13)
#define TIM14 (&mockTIM14)
#define I2C1  (&mockI2C1)
#define USART2 (&mockUSART2)

#define GPIO_PIN_0  ((uint16_t)0x0001)
#define GPIO_PIN_1  ((uint16_t)0x0002)
#define GPIO_PIN_3  ((uint16_t)0x0008)
#define GPIO_PIN_4  ((uint16_t)0x0010)
#define GPIO_PIN_5  ((uint16_t)0x0020)
#define GPIO_PIN_7  ((uint16_t)0x0080)
#define GPIO_PIN_8  ((uint16_t)0x0100)
#define GPIO_PIN_13 ((uint16_t)0x2000)
#define GPIO_PIN_14 ((uint16_t)0x4000)
#define GPIO_PIN_15 ((uint16_t)0x8000)

#define GPIO_MODE_OUTPUT_PP          1u
#define GPIO_MODE_IT_RISING_FALLING  2u
#define GPIO_NOPULL                  0u
#define GPIO_PULLDOWN                2u
#define GPIO_SPEED_FREQ_LOW          0u

typedef struct { uint32_t Pin, Mode, Pull, Speed, Alternate; } GPIO_InitTypeDef;

typedef struct { uint32_t Prescaler, CounterMode, Period, ClockDivision, RepetitionCounter, AutoReloadPreload; } TIM_Base_InitTypeDef;
typedef struct { TIM_TypeDef *Instance; TIM_Base_InitTypeDef Init; } TIM_HandleTypeDef;
typedef struct { uint32_t OCMode, Pulse, OCPolarity, OCNPolarity, OCFastMode, OCIdleState, OCNIdleState; } TIM_OC_InitTypeDef;
typedef struct { uint32_t MasterOutputTrigger, MasterSlaveMode; } TIM_MasterConfigTypeDef;

#define TIM_CHANNEL_1                   0u
#define TIM_COUNTERMODE_UP              0u
#define TIM_CLOCKDIVISION_DIV1          0u
#define TIM_AUTORELOAD_PRELOAD_DISABLE  0u
#define TIM_OCMODE_PWM1                 0u
#define TIM_OCPOLARITY_HIGH             0u
#define TIM_OCFAST_DISABLE              0u
#define TIM_TRGO_RESET                  0u
#define TIM_MASTERSLAVEMODE_DISABLE     0u

#define __HAL_TIM_SET_COMPARE(h, ch, v) ((h)->Instance->CCR1 = (v))
#define __HAL_TIM_GET_AUTORELOAD(h)     ((h)->Instance->ARR)

typedef struct { uint32_t ClockSpeed, DutyCycle, OwnAddress1, AddressingMode, DualAddressMode, OwnAddress2, GeneralCallMode, NoStretchMode; } I2C_InitTypeDef;
typedef struct { I2C_TypeDef *Instance; I2C_InitTypeDef Init; } I2C_HandleTypeDef;
typedef enum { HAL_I2C_STATE_READY = 0x20, HAL_I2C_STATE_BUSY_TX = 0x21 } HAL_I2C_StateTypeDef;
#define HAL_I2C_ERROR_NONE        0u
#define I2C_FIRST_FRAME           1u
#define I2C_LAST_FRAME            2u
#define I2C_DUTYCYCLE_2           0u
#define I2C_ADDRESSINGMODE_7BIT   0u
#define I2C_DUALADDRESS_DISABLE   0u
#define I2C_GENERALCALL_DISABLE   0u
#define I2C_NOSTRETCH_DISABLE     0u

typedef struct { uint32_t BaudRate, WordLength, StopBits, Parity, Mode, HwFlowCtl, OverSampling; } UART_InitTypeDef;
typedef struct { USART_TypeDef *Instance; UART_InitTypeDef Init; volatile uint32_t gState; volatile uint32_t RxState; } UART_HandleTypeDef;
#define HAL_UART_STATE_READY    0x20u
#define HAL_UART_STATE_BUSY_TX  0x21u
#define HAL_UART_STATE_BUSY_RX  0x22u
#define UART_WORDLENGTH_8B   0u
#define UART_STOPBITS_1      0u
#define UART_PARITY_NONE     0u
#define UART_MODE_TX_RX      0u
#define UART_HWCONTROL_NONE  0u
#define UART_OVERSAMPLING_16 0u

typedef struct { uint32_t PLLState, PLLSource, PLLM, PLLN, PLLP, PLLQ; } RCC_PLLInitTypeDef;
typedef struct { uint32_t OscillatorType, HSEState; RCC_PLLInitTypeDef PLL; } RCC_OscInitTypeDef;
typedef struct { uint32_t ClockType, SYSCLKSource, AHBCLKDivider, APB1CLKDivider, APB2CLKDivider; } RCC_ClkInitTypeDef;
#define RCC_OSCILLATORTYPE_HSE   0u
#define RCC_HSE_ON               0u
#define RCC_PLL_ON               0u
#define RCC_PLLSOURCE_HSE        0u
#define RCC_PLLP_DIV2            0u
#define RCC_CLOCKTYPE_HCLK       1u
#define RCC_CLOCKTYPE_SYSCLK     2u
#define RCC_CLOCKTYPE_PCLK1      4u
#define RCC_CLOCKTYPE_PCLK2      8u
#define RCC_SYSCLKSOURCE_PLLCLK  0u
#define RCC_SYSCLK_DIV1          0u
#define RCC_HCLK_DIV2            0u
#define RCC_HCLK_DIV4            0u
#define FLASH_LATENCY_5          5u
#define PWR_REGULATOR_VOLTAGE_SCALE1 0u
#define __HAL_RCC_PWR_CLK_ENABLE()   ((void)0)
#define __HAL_PWR_VOLTAGESCALING_CONFIG(x) ((void)(x))
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOD_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOE_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOH_CLK_ENABLE() ((void)0)

void     __disable_irq(void);
uint32_t __get_PRIMASK(void);
void     __set_PRIMASK(uint32_t deger);

HAL_StatusTypeDef HAL_Init(void);
uint32_t HAL_GetTick(void);
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *a);
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *a, uint32_t b);
void HAL_NVIC_SetPriority(IRQn_Type irq, uint32_t a, uint32_t b);
void HAL_NVIC_EnableIRQ(IRQn_Type irq);

void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *init);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState durum);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin);

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *h, TIM_OC_InitTypeDef *c, uint32_t ch);
HAL_StatusTypeDef HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *h, TIM_MasterConfigTypeDef *c);
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *h, uint32_t ch);
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h);

HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef *h);
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *h, uint16_t adres, uint32_t deneme, uint32_t sure);
HAL_StatusTypeDef HAL_I2C_Master_Seq_Transmit_IT(I2C_HandleTypeDef *h, uint16_t adres, uint8_t *veri, uint16_t n, uint32_t secenek);
HAL_StatusTypeDef HAL_I2C_Master_Seq_Receive_IT(I2C_HandleTypeDef *h, uint16_t adres, uint8_t *veri, uint16_t n, uint32_t secenek);
HAL_I2C_StateTypeDef HAL_I2C_GetState(I2C_HandleTypeDef *h);
uint32_t HAL_I2C_GetError(I2C_HandleTypeDef *h);

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *h);
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *veri, uint16_t n);
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *h, const uint8_t *veri, uint16_t n);

void HAL_GPIO_EXTI_Callback(uint16_t pin);
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *h);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *h);
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *h);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *h);

#endif
