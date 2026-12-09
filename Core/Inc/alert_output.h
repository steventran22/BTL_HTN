/*
 * alert_output.h
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#ifndef INC_ALERT_OUTPUT_H_
#define INC_ALERT_OUTPUT_H_

#include "stm32f1xx_hal.h"
#include "sensors_module.h"
#include "fatigue_evaluator.h"
#include "alert_config.h"
#include <stdint.h>
#include <stdbool.h>

/* Cấu hình chân LED & Còi (lấy từ alert_config.h nếu đã định nghĩa) */
#ifndef ALERT_LED_PORT
#define ALERT_LED_PORT           GPIOB
#endif
#ifndef ALERT_LED_PIN
#define ALERT_LED_PIN            GPIO_PIN_1
#endif
#ifndef ALERT_LED_ACTIVE_HIGH
#define ALERT_LED_ACTIVE_HIGH    1U
#endif

#ifndef ALERT_BUZZER_PORT
#define ALERT_BUZZER_PORT        GPIOB
#endif
#ifndef ALERT_BUZZER_PIN
#define ALERT_BUZZER_PIN         GPIO_PIN_2
#endif
#ifndef ALERT_BUZZER_ACTIVE_HIGH
#define ALERT_BUZZER_ACTIVE_HIGH 1U
#endif

/* Cấu hình chân LCD 16x2 (4-bit, RW -> GND) trên GPIOB */
#define ALERT_LCD_RS_PORT        GPIOB
#define ALERT_LCD_RS_PIN         GPIO_PIN_10
#define ALERT_LCD_E_PORT         GPIOB
#define ALERT_LCD_E_PIN          GPIO_PIN_11
#define ALERT_LCD_D4_PORT        GPIOB
#define ALERT_LCD_D4_PIN         GPIO_PIN_12
#define ALERT_LCD_D5_PORT        GPIOB
#define ALERT_LCD_D5_PIN         GPIO_PIN_13
#define ALERT_LCD_D6_PORT        GPIOB
#define ALERT_LCD_D6_PIN         GPIO_PIN_14
#define ALERT_LCD_D7_PORT        GPIOB
#define ALERT_LCD_D7_PIN         GPIO_PIN_15

/* Chu kỳ cập nhật LCD & gửi log UART (ms) */
#define ALERT_LCD_PERIOD_MS      200U
#ifndef ALERT_UART_PERIOD_MS
#define ALERT_UART_PERIOD_MS     500U
#endif

void AlertOutput_Init(UART_HandleTypeDef *huart_log);
void AlertOutput_Update(uint32_t now_ms,
                        const SensorData_t *sensor,
                        const FatigueStatus_t *fatigue);

#endif /* INC_ALERT_OUTPUT_H_ */
