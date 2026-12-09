/*
 * fatigue_evaluator.h
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#ifndef INC_FATIGUE_EVALUATOR_H_
#define INC_FATIGUE_EVALUATOR_H_

#include "sensors_module.h"
#include <stdint.h>
#include <stdbool.h>

typedef enum {
  FATIGUE_NORMAL = 0,   // Tỉnh táo
  FATIGUE_WARNING = 1,  // Có dấu hiệu buồn ngủ sớm
  FATIGUE_ALERT = 2     // Nguy cơ buồn ngủ cao -> cần cảnh báo mạnh
} FatigueLevel_t;

typedef struct {
  FatigueLevel_t level;
  uint8_t        score;            // Điểm đánh giá 0..100
  uint32_t       eye_closed_ms;    // Thời gian nhắm mắt liên tục (ms)
  uint32_t       head_nod_ms;      // Thời gian cúi/nghiêng đầu quá ngưỡng liên tục (ms)
  bool           hr_low_flag;      // Cờ nhịp tim thấp hơn ngưỡng
  bool           hr_stale_flag;    // Cờ tín hiệu nhịp tim lâu không cập nhật
} FatigueStatus_t;

void Fatigue_Init(void);
void Fatigue_Evaluate(const SensorData_t *sensor, FatigueStatus_t *out_status);

#endif /* INC_FATIGUE_EVALUATOR_H_ */
