/*
 * lcd16x2.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Admin
 */

#ifndef INC_LCD16X2_H_
#define INC_LCD16X2_H_

#include "stm32f1xx_hal.h"
#include "alert_config.h"
#include "sensors_module.h"
#include "fatigue_evaluator.h"
#include <stdint.h>
#include <stdbool.h>

#ifndef LCD16X2_RS_PORT
#define LCD16X2_RS_PORT       GPIOB
#endif
#ifndef LCD16X2_RS_PIN
#define LCD16X2_RS_PIN        GPIO_PIN_10
#endif

#ifndef LCD16X2_E_PORT
#define LCD16X2_E_PORT        GPIOB
#endif
#ifndef LCD16X2_E_PIN
#define LCD16X2_E_PIN         GPIO_PIN_11
#endif

#ifndef LCD16X2_D4_PORT
#define LCD16X2_D4_PORT       GPIOB
#endif
#ifndef LCD16X2_D4_PIN
#define LCD16X2_D4_PIN        GPIO_PIN_12
#endif

#ifndef LCD16X2_D5_PORT
#define LCD16X2_D5_PORT       GPIOB
#endif
#ifndef LCD16X2_D5_PIN
#define LCD16X2_D5_PIN        GPIO_PIN_13
#endif

#ifndef LCD16X2_D6_PORT
#define LCD16X2_D6_PORT       GPIOB
#endif
#ifndef LCD16X2_D6_PIN
#define LCD16X2_D6_PIN        GPIO_PIN_14
#endif

#ifndef LCD16X2_D7_PORT
#define LCD16X2_D7_PORT       GPIOB
#endif
#ifndef LCD16X2_D7_PIN
#define LCD16X2_D7_PIN        GPIO_PIN_15
#endif

#ifndef LCD16X2_REFRESH_MS
#define LCD16X2_REFRESH_MS    250U
#endif

void LCD16X2_Init(void);
void LCD16X2_Clear(void);
void LCD16X2_SetCursor(uint8_t row, uint8_t col);
void LCD16X2_Print(const char *str);
void LCD16X2_DisplayStatus(const SensorData_t *sensor, const FatigueStatus_t *fatigue);

#endif /* INC_LCD16X2_H_ */
