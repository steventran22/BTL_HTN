/*
 * freertos_app.h
 *
 *  Created on: Dec 7, 2026
 *      Author: Admin
 */

#ifndef INC_FREERTOS_APP_H_
#define INC_FREERTOS_APP_H_

#include "stm32f1xx_hal.h"
#include "sensors_module.h"
#include "fatigue_evaluator.h"
#include "alert_output.h"

void AppRTOS_Init(TIM_HandleTypeDef *htim_hr,
                 ADC_HandleTypeDef *hadc_angle,
                 UART_HandleTypeDef *huart_log);

#endif /* INC_FREERTOS_APP_H_ */
