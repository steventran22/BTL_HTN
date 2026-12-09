/*
 * sensors_module.h
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#ifndef INC_SENSORS_MODULE_H_
#define INC_SENSORS_MODULE_H_

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
  EYE_STATE_OPEN = 0,
  EYE_STATE_CLOSED = 1
} EyeState_t;

typedef struct {
  uint32_t hr_period_us;      // Chu kỳ xung nhịp tim (us)
  float    hr_bpm_raw;        // Nhịp tim thô (BPM)
  float    hr_bpm_filtered;   // Nhịp tim sau lọc EMA (BPM)
  bool     hr_signal_valid;   // Cờ báo có tín hiệu nhịp tim hợp lệ

  uint16_t adc_raw;           // Giá trị ADC 12-bit (0..4095) trên PA2
  float    head_angle_deg;    // Góc đầu quy đổi (độ)

  EyeState_t eye_state;       // Trạng thái mắt từ nút nhấn PB0
  uint32_t   last_update_ms;  // Mốc thời gian cập nhật gần nhất
} SensorData_t;

/* Khởi tạo đo nhịp tim (TIM3 IC + Update IT) và hiệu chuẩn ADC1 */
void Sensors_Init(TIM_HandleTypeDef *htim_hr, ADC_HandleTypeDef *hadc_angle);

/* Cập nhật định kỳ trạng thái nút nhấn PB0 và góc đầu ADC1 (non-blocking) */
void Sensors_Update(uint32_t now_ms, SensorData_t *out_data);

/* Gọi từ HAL_TIM_IC_CaptureCallback khi có ngắt Input Capture */
void Sensors_TIM3_IC_Callback(TIM_HandleTypeDef *htim);

/* Gọi từ HAL_TIM_PeriodElapsedCallback khi TIM3 tràn bộ đếm */
void Sensors_TIM3_PeriodElapsed_Callback(TIM_HandleTypeDef *htim);

#endif /* INC_SENSORS_MODULE_H_ */
