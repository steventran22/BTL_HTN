/*
 * alert_config.h
 *
 *  Created on: Nov 30, 2026
 *      Author: Admin
 */

#ifndef INC_ALERT_CONFIG_H_
#define INC_ALERT_CONFIG_H_

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* ================= NGƯỠNG MÁY TRẠNG THÁI CẢNH BÁO 2 MỨC ================= */
#define ALERT_SCORE_WARN_ENTER        40U     // Ngưỡng vào mức cảnh báo 1 (WARNING)
#define ALERT_SCORE_WARN_EXIT         30U     // Ngưỡng thoát WARNING (hysteresis)

#define ALERT_SCORE_ALERT_ENTER       75U     // Ngưỡng vào mức cảnh báo 2 (ALERT)
#define ALERT_SCORE_ALERT_EXIT        60U     // Ngưỡng thoát ALERT về mức thấp hơn

#define ALERT_MIN_HOLD_MS             300U    // Thời gian giữ tối thiểu trước khi đổi trạng thái

/* ================= CHU KỲ LED & BUZZER (MS) ================= */
#define WARN_LED_PERIOD_MS            600U    // Nháy chậm khi WARNING
#define ALERT_LED_PERIOD_MS           150U    // Nháy nhanh khi ALERT

#define WARN_BUZZER_PERIOD_MS         800U    // Chu kỳ bíp ngắt quãng ở mức WARNING
#define WARN_BUZZER_ON_MS             100U    // Thời gian kêu mỗi nhịp bíp ở WARNING

#define ALERT_BUZZER_PERIOD_MS        200U    // Chu kỳ bíp nhanh ở mức ALERT
#define ALERT_BUZZER_ON_MS            120U    // Thời gian kêu mỗi nhịp bíp ở ALERT

/* ================= CHU KỲ CẬP NHẬT LCD & LOG UART (MS) ================= */
#define LCD_REFRESH_PERIOD_MS         200U
#define UART_LOG_PERIOD_MS            500U
#define UART_TX_TIMEOUT_MS            50U

/* ================= MỨC TÍCH CỰC CỦA LED & BUZZER ================= */
#define LED_WARN_ACTIVE_STATE         GPIO_PIN_SET
#define LED_ALERT_ACTIVE_STATE        GPIO_PIN_SET
#define BUZZER_ACTIVE_STATE           GPIO_PIN_SET

#define ALERT_LED_ACTIVE_HIGH         1U
#define ALERT_BUZZER_ACTIVE_HIGH      1U

/* ================= PHÂN CÔNG CHÂN GPIO LCD 16X2 (4-BIT, RW -> GND) ================= */
#define LCD_RS_GPIO_Port              GPIOB
#define LCD_RS_Pin                    GPIO_PIN_10     // LCD1 pin 4 (RS)

#define LCD_E_GPIO_Port               GPIOB
#define LCD_E_Pin                     GPIO_PIN_11     // LCD1 pin 6 (E)

#define LCD_D4_GPIO_Port              GPIOB
#define LCD_D4_Pin                    GPIO_PIN_12     // LCD1 pin 11 (D4)

#define LCD_D5_GPIO_Port              GPIOB
#define LCD_D5_Pin                    GPIO_PIN_13     // LCD1 pin 12 (D5)

#define LCD_D6_GPIO_Port              GPIOB
#define LCD_D6_Pin                    GPIO_PIN_14     // LCD1 pin 13 (D6)

#define LCD_D7_GPIO_Port              GPIOB
#define LCD_D7_Pin                    GPIO_PIN_15     // LCD1 pin 14 (D7)

/* Alias tương thích với lcd16x2.h */
#ifndef LCD16X2_RS_PORT
#define LCD16X2_RS_PORT               LCD_RS_GPIO_Port
#define LCD16X2_RS_PIN                LCD_RS_Pin
#define LCD16X2_E_PORT                LCD_E_GPIO_Port
#define LCD16X2_E_PIN                 LCD_E_Pin
#define LCD16X2_D4_PORT               LCD_D4_GPIO_Port
#define LCD16X2_D4_PIN                LCD_D4_Pin
#define LCD16X2_D5_PORT               LCD_D5_GPIO_Port
#define LCD16X2_D5_PIN                LCD_D5_Pin
#define LCD16X2_D6_PORT               LCD_D6_GPIO_Port
#define LCD16X2_D6_PIN                LCD_D6_Pin
#define LCD16X2_D7_PORT               LCD_D7_GPIO_Port
#define LCD16X2_D7_PIN                LCD_D7_Pin
#define LCD16X2_REFRESH_MS            LCD_REFRESH_PERIOD_MS
#endif

/* ================= PHÂN CÔNG CHÂN GPIO LED & BUZZER ================= */
/* LED đỏ D2 nối tại PB1 qua R2 (220R) */
#define LED_ALERT_GPIO_Port           GPIOB
#define LED_ALERT_Pin                 GPIO_PIN_1

/* Buzzer BUZ1/BUZ3 nối tại PB2 */
#define BUZZER_GPIO_Port              GPIOB
#define BUZZER_Pin                    GPIO_PIN_2

/* Alias tương thích với alert_output.h / alert_output.c */
#ifndef ALERT_LED_PORT
#define ALERT_LED_PORT                LED_ALERT_GPIO_Port
#define ALERT_LED_PIN                 LED_ALERT_Pin
#define ALERT_BUZZER_PORT             BUZZER_GPIO_Port
#define ALERT_BUZZER_PIN              BUZZER_Pin
#define ALERT_UART_PERIOD_MS          UART_LOG_PERIOD_MS
#endif

#endif /* INC_ALERT_CONFIG_H_ */
