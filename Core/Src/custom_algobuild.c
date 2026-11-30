#include "custom_algobuild.h"
#include "app_algobuild.h"

#include "FreeRTOS.h"
#include "task.h"
#include "algo_builder.h"
#include "ab_sensor_hub.h"
#include "app_mems_int_pin_a_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEFAULT_UHCCR1_VAL  100 /* 10kHz/100 value */
#define DEFAULT_UHCCR2_VAL  200 /* 10kHz/50 value */
#define DEFAULT_UHCCR3_VAL  625 /* 10kHz/16 value */
#define DEFAULT_UHCCR4_VAL  400 /* 10kHz/25 value */

extern sensor_hub_data_t sensor_hub_data;

void AlgoBuilder_Init(void)
{
  /* Initialize input with interrupt for DRDY signal */
  set_mems_int_pin_a_exti();

  /* Initialize sensors */
  BSP_SENSOR_ACC_Init();
  BSP_SENSOR_GYR_Init();
  BSP_SENSOR_MAG_Init();

  BSP_SENSOR_ACC_Enable();
  BSP_SENSOR_GYR_Enable();
  BSP_SENSOR_MAG_Enable();

  AB_Init();
  MotionFX_6X_Init();
  MotionFX_9X_Init();
}

/**
  * @brief  Handles the precise time
  * @param  Msg the time part of the stream
  * @retval None
  */
void Time_Handler(void)
{
  sensor_hub_data.timestamp_us = xTaskGetTickCount();
}

#ifdef __cplusplus
}
#endif