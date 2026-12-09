/*
 * fatigue_evaluator.c
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#include "fatigue_evaluator.h"
#include <math.h>

/* Các ngưỡng có thể tinh chỉnh theo thực nghiệm / mô phỏng */
#define EYE_MINOR_MS              400U      // Nhắm mắt > 0.4s -> cộng điểm nhẹ
#define EYE_WARN_MS               1500U     // Nhắm mắt >= 1.5s -> cảnh báo sớm
#define EYE_ALERT_MS              3000U     // Nhắm mắt >= 3.0s -> nguy hiểm

#define HEAD_ANGLE_LIMIT_DEG      20.0f     // Lệch >= ±20 độ (cúi hoặc ngước)
#define HEAD_MINOR_MS             400U      // Đầu lệch >= ±20 độ kéo dài >= 0.4s
#define HEAD_WARN_MS              1500U     // Đầu lệch >= ±20 độ >= 1.5s -> WARNING
#define HEAD_ALERT_MS             2000U     // Đầu lệch >= ±20 độ >= 2.0s -> ALERT

#define HR_STALE_TIMEOUT_MS       3000U     // Quá 3s không có xung nhịp tim mới
#define HR_DROP_MILD_RATIO        0.20f     // Nhịp tim giảm >= 20% so với baseline
#define HR_DROP_MODERATE_RATIO    0.30f     // Nhịp tim giảm >= 30% so với baseline
#define HR_SCORE_MILD_DROP        10U       // Tăng điểm nhẹ khi giảm ~20%
#define HR_SCORE_MODERATE_DROP    20U       // Tăng điểm rõ hơn khi giảm >= 30%

#define SCORE_WARN_THRESHOLD      40U
#define SCORE_ALERT_THRESHOLD     75U

static uint32_t       s_last_eval_ms = 0U;
static bool           s_initialized = false;
static FatigueLevel_t s_state = FATIGUE_NORMAL;

static uint32_t s_eye_closed_acc_ms = 0U;
static uint32_t s_head_nod_acc_ms = 0U;

static uint32_t s_last_hr_period_us = 0U;
static uint32_t s_last_hr_beat_ms = 0U;
static bool     s_has_hr_beat = false;
static float    s_hr_baseline_bpm = 0.0f;

static FatigueLevel_t Step_Fatigue_FSM(FatigueLevel_t current_state,
                                       uint32_t eye_ms,
                                       uint32_t head_ms,
                                       uint32_t score)
{
  bool reach_alert = (eye_ms >= EYE_ALERT_MS) ||
                     (head_ms >= HEAD_ALERT_MS) ||
                     (score >= SCORE_ALERT_THRESHOLD);

  bool reach_warn  = (eye_ms >= EYE_WARN_MS) ||
                     (head_ms >= HEAD_WARN_MS) ||
                     (score >= SCORE_WARN_THRESHOLD);

  switch (current_state)
  {
    case FATIGUE_NORMAL:
      if (reach_alert)
      {
        return FATIGUE_ALERT;
      }
      if (reach_warn)
      {
        return FATIGUE_WARNING;
      }
      return FATIGUE_NORMAL;

    case FATIGUE_WARNING:
      if (reach_alert)
      {
        return FATIGUE_ALERT;
      }
      if (!reach_warn)
      {
        return FATIGUE_NORMAL;
      }
      return FATIGUE_WARNING;

    case FATIGUE_ALERT:
      if (reach_alert)
      {
        return FATIGUE_ALERT;
      }
      if (reach_warn)
      {
        return FATIGUE_WARNING;
      }
      return FATIGUE_NORMAL;

    default:
      s_state = FATIGUE_NORMAL;
      return FATIGUE_NORMAL;
  }
}

void Fatigue_Init(void)
{
  s_last_eval_ms = 0U;
  s_initialized = false;
  s_state = FATIGUE_NORMAL;
  s_eye_closed_acc_ms = 0U;
  s_head_nod_acc_ms = 0U;
  s_last_hr_period_us = 0U;
  s_last_hr_beat_ms = 0U;
  s_has_hr_beat = false;
  s_hr_baseline_bpm = 0.0f;
}

void Fatigue_Evaluate(const SensorData_t *sensor, FatigueStatus_t *out_status)
{
  if ((sensor == NULL) || (out_status == NULL))
  {
    return;
  }

  uint32_t now_ms = sensor->last_update_ms;
  uint32_t dt_ms = 0U;

  if (!s_initialized)
  {
    s_last_eval_ms = now_ms;
    s_last_hr_beat_ms = now_ms;
    s_state = FATIGUE_NORMAL;
    s_initialized = true;
  }
  else
  {
    if (now_ms >= s_last_eval_ms)
    {
      dt_ms = now_ms - s_last_eval_ms;
    }
    s_last_eval_ms = now_ms;
  }

  /* 1. Tích lũy thời gian nhắm mắt */
  if (sensor->eye_state == EYE_STATE_CLOSED)
  {
    s_eye_closed_acc_ms += dt_ms;
  }
  else
  {
    s_eye_closed_acc_ms = (s_eye_closed_acc_ms > (dt_ms * 2U))
                            ? (s_eye_closed_acc_ms - (dt_ms * 2U))
                            : 0U;
  }

  /* 2. Tích lũy thời gian cúi hoặc ngước đầu vượt ngưỡng (±20 độ) */
  bool head_abnormal = (fabsf(sensor->head_angle_deg) >= HEAD_ANGLE_LIMIT_DEG);
  if (head_abnormal)
  {
    s_head_nod_acc_ms += dt_ms;
  }
  else
  {
    s_head_nod_acc_ms = (s_head_nod_acc_ms > (dt_ms * 2U))
                        ? (s_head_nod_acc_ms - (dt_ms * 2U))
                        : 0U;
  }

  /* 3. Kiểm tra trạng thái nhịp tim & chốt nhịp tim bình thường ban đầu */
  if (sensor->hr_signal_valid && (sensor->hr_period_us > 0U))
  {
    if (!s_has_hr_beat || (sensor->hr_period_us != s_last_hr_period_us))
    {
      s_last_hr_period_us = sensor->hr_period_us;
      s_last_hr_beat_ms = now_ms;
      s_has_hr_beat = true;
    }
  }

  if (now_ms < s_last_hr_beat_ms)
  {
    s_last_hr_beat_ms = now_ms;
  }

  bool hr_stale = (!sensor->hr_signal_valid) ||
                  (!s_has_hr_beat) ||
                  ((now_ms - s_last_hr_beat_ms) > HR_STALE_TIMEOUT_MS);

  bool hr_has_valid_bpm = sensor->hr_signal_valid &&
                          (!hr_stale) &&
                          (sensor->hr_bpm_filtered > 0.0f);

  if (hr_has_valid_bpm && (s_hr_baseline_bpm <= 0.0f))
  {
    s_hr_baseline_bpm = sensor->hr_bpm_filtered;
  }

  float hr_drop_ratio = 0.0f;
  if (hr_has_valid_bpm && (s_hr_baseline_bpm > 0.0f) &&
      (sensor->hr_bpm_filtered < s_hr_baseline_bpm))
  {
    hr_drop_ratio = (s_hr_baseline_bpm - sensor->hr_bpm_filtered) / s_hr_baseline_bpm;
  }

  bool hr_low = (hr_drop_ratio >= HR_DROP_MILD_RATIO);

  /* 4. Tính điểm mệt mỏi (0..100) */
  uint32_t score = 0U;

  if (s_eye_closed_acc_ms >= EYE_ALERT_MS)
  {
    score += 65U;
  }
  else if (s_eye_closed_acc_ms >= EYE_WARN_MS)
  {
    score += 40U;
  }
  else if (s_eye_closed_acc_ms > EYE_MINOR_MS)
  {
    score += 15U;
  }

  if (s_head_nod_acc_ms >= HEAD_ALERT_MS)
  {
    score += 60U;
  }
  else if (s_head_nod_acc_ms >= HEAD_WARN_MS)
  {
    score += 40U;
  }
  else if (s_head_nod_acc_ms >= HEAD_MINOR_MS)
  {
    score += 15U;
  }

  /* Nhịp tim giảm 20-30% so với baseline chỉ tăng score, không tự kích hoạt cảnh báo */
  if (hr_drop_ratio >= HR_DROP_MODERATE_RATIO)
  {
    score += HR_SCORE_MODERATE_DROP;
  }
  else if (hr_drop_ratio >= HR_DROP_MILD_RATIO)
  {
    score += HR_SCORE_MILD_DROP;
  }

  if (score > 100U)
  {
    score = 100U;
  }

  /* 5. Cập nhật máy trạng thái 3 mức */
  s_state = Step_Fatigue_FSM(s_state,
                             s_eye_closed_acc_ms,
                             s_head_nod_acc_ms,
                             score);

  out_status->level         = s_state;
  out_status->score         = (uint8_t)score;
  out_status->eye_closed_ms = s_eye_closed_acc_ms;
  out_status->head_nod_ms   = s_head_nod_acc_ms;
  out_status->hr_low_flag   = hr_low;
  out_status->hr_stale_flag = hr_stale;
}
