#ifndef STUB_HAL
#define STUB_HAL
#include <stdint.h>
typedef struct { uint32_t ODR; } GPIO_TypeDef;
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
static inline void HAL_GPIO_WritePin(GPIO_TypeDef *p, uint16_t pin, GPIO_PinState s){ if(s) p->ODR |= pin; else p->ODR &= ~pin; }
typedef struct { int dummy; } I2C_HandleTypeDef;
typedef enum { HAL_OK=0, HAL_ERROR } HAL_StatusTypeDef;
typedef enum { HAL_I2C_STATE_READY=0x20 } HAL_I2C_StateTypeDef;
#define HAL_I2C_ERROR_NONE 0u
#define I2C_FIRST_FRAME 1u
#define I2C_LAST_FRAME 2u
static inline uint32_t HAL_GetTick(void){return 0;}
static inline HAL_I2C_StateTypeDef HAL_I2C_GetState(I2C_HandleTypeDef*h){(void)h;return HAL_I2C_STATE_READY;}
static inline uint32_t HAL_I2C_GetError(I2C_HandleTypeDef*h){(void)h;return 0;}
static inline HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef*h){(void)h;return HAL_OK;}
static inline HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef*h){(void)h;return HAL_OK;}
static inline HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef*h,uint16_t a,uint32_t t,uint32_t o){(void)h;(void)a;(void)t;(void)o;return HAL_OK;}
static inline HAL_StatusTypeDef HAL_I2C_Master_Seq_Transmit_IT(I2C_HandleTypeDef*h,uint16_t a,uint8_t*d,uint16_t n,uint32_t o){(void)h;(void)a;(void)d;(void)n;(void)o;return HAL_OK;}
static inline HAL_StatusTypeDef HAL_I2C_Master_Seq_Receive_IT(I2C_HandleTypeDef*h,uint16_t a,uint8_t*d,uint16_t n,uint32_t o){(void)h;(void)a;(void)d;(void)n;(void)o;return HAL_OK;}
#endif
