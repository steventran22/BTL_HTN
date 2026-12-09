/*
 * sensors_module.c
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#include "sensors_module.h"

/* Tham số cấu hình của module cảm biến */
#define HR_TIMER_OVERFLOW_TICKS   65536UL
#define HR_MIN_PERIOD_US        200000UL    // Tương đương tối đa 300 BPM (0.2 s)
#define HR_MAX_PERIOD_US        3000000UL   // Tương đương tối thiểu 20 BPM (3.0 s)
#define HR_EMA_ALPHA            0.25f

#define ADC_SAMPLE_PERIOD_MS    50U         // Lấy mẫu góc đầu mỗi 50 ms (20 Hz)
#define ADC_MAX_COUNTS          2702.0f
#define HEAD_ANGLE_MIN_DEG      (-45.0f)
#define HEAD_ANGLE_SPAN_DEG     90.0f
#define HEAD_ANGLE_EMA_ALPHA    0.30f

#define BTN_DEBOUNCE_MS         30U

/* Con trỏ ngoại vi được truyền vào từ main.c */
static TIM_HandleTypeDef *s_htim_hr = NULL;
static ADC_HandleTypeDef *s_hadc_angle = NULL;

/* Trạng thái nội bộ TIM Input Capture */
static volatile uint32_t s_ic_last_capture = 0U;
static volatile uint32_t s_ic_overflows = 0U;
static volatile bool     s_ic_has_first_edge = false;
static volatile uint32_t s_hr_period_us = 0U;
static volatile float    s_hr_bpm_raw = 0.0f;
static volatile float    s_hr_bpm_filtered = 0.0f;
static volatile bool     s_hr_valid = false;

/* Trạng thái nội bộ ADC1 & nút nhấn PB0 */
static uint32_t   s_last_adc_ms = 0U;
static uint16_t   s_adc_raw = 0U;
static float      s_head_angle_deg = 0.0f;
static bool       s_head_angle_initialized = false;

static uint8_t    s_btn_stable = 1U;        // Pull-up: 1 = thả, 0 = nhấn GND
static uint8_t    s_btn_last_read = 1U;
static uint32_t   s_btn_debounce_ms = 0U;
static EyeState_t s_eye_state = EYE_STATE_OPEN;

static uint16_t Read_HeadAngle_ADC(void)
{
  uint16_t raw = s_adc_raw;
  if (s_hadc_angle == NULL)
  {
    return raw;
  }

  if (HAL_ADC_Start(s_hadc_angle) == HAL_OK)
  {
    if (HAL_ADC_PollForConversion(s_hadc_angle, 10U) == HAL_OK)
    {
      raw = (uint16_t)HAL_ADC_GetValue(s_hadc_angle);
    }
    HAL_ADC_Stop(s_hadc_angle);
  }
  return raw;
}

static float Convert_AdcToAngleDeg(uint16_t raw)
{
  return (((float)raw / ADC_MAX_COUNTS) * HEAD_ANGLE_SPAN_DEG) + HEAD_ANGLE_MIN_DEG;
}

static void Update_EyeButton(uint32_t now_ms)
{
  uint8_t reading = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) ? 0U : 1U;

  if (reading != s_btn_last_read)
  {
    s_btn_last_read = reading;
    s_btn_debounce_ms = now_ms;
  }

  if ((now_ms - s_btn_debounce_ms) >= BTN_DEBOUNCE_MS)
  {
    if (reading != s_btn_stable)
    {
      s_btn_stable = reading;
      s_eye_state = (s_btn_stable == 0U) ? EYE_STATE_CLOSED : EYE_STATE_OPEN;
    }
  }
}

void Sensors_Init(TIM_HandleTypeDef *htim_hr, ADC_HandleTypeDef *hadc_angle)
{
  s_htim_hr = htim_hr;
  s_hadc_angle = hadc_angle;

  s_ic_last_capture = 0U;
  s_ic_overflows = 0U;
  s_ic_has_first_edge = false;
  s_hr_period_us = 0U;
  s_hr_bpm_raw = 0.0f;
  s_hr_bpm_filtered = 0.0f;
  s_hr_valid = false;

  s_last_adc_ms = 0U;
  s_adc_raw = 0U;
  s_head_angle_deg = 0.0f;
  s_head_angle_initialized = false;

  if (s_hadc_angle != NULL)
  {
    HAL_ADCEx_Calibration_Start(s_hadc_angle);
  }

  if (s_htim_hr != NULL)
  {
    __HAL_TIM_CLEAR_FLAG(s_htim_hr, TIM_FLAG_UPDATE | TIM_FLAG_CC1);
    __HAL_TIM_ENABLE_IT(s_htim_hr, TIM_IT_UPDATE);
    HAL_TIM_IC_Start_IT(s_htim_hr, TIM_CHANNEL_1);
  }
}

void Sensors_Update(uint32_t now_ms, SensorData_t *out_data)
{
  if (out_data == NULL)
  {
    return;
  }

  Update_EyeButton(now_ms);

  if ((now_ms - s_last_adc_ms) >= ADC_SAMPLE_PERIOD_MS)
  {
    s_last_adc_ms = now_ms;
    s_adc_raw = Read_HeadAngle_ADC();
    float angle_raw_deg = Convert_AdcToAngleDeg(s_adc_raw);

    if (!s_head_angle_initialized)
    {
      s_head_angle_deg = angle_raw_deg;
      s_head_angle_initialized = true;
    }
    else
    {
      s_head_angle_deg = (HEAD_ANGLE_EMA_ALPHA * angle_raw_deg)
                       + ((1.0f - HEAD_ANGLE_EMA_ALPHA) * s_head_angle_deg);
    }
  }

  /* Chụp snapshot an toàn các biến chia sẻ với ngắt Timer Input Capture */
  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  out_data->hr_period_us    = s_hr_period_us;
  out_data->hr_bpm_raw      = s_hr_bpm_raw;
  out_data->hr_bpm_filtered = s_hr_bpm_filtered;
  out_data->hr_signal_valid = s_hr_valid;

  __set_PRIMASK(primask);

  out_data->adc_raw         = s_adc_raw;
  out_data->head_angle_deg  = s_head_angle_deg;
  out_data->eye_state       = s_eye_state;
  out_data->last_update_ms  = now_ms;
}

void Sensors_TIM3_IC_Callback(TIM_HandleTypeDef *htim)
{
  if ((s_htim_hr == NULL) || (htim == NULL) || (htim->Instance != s_htim_hr->Instance))
  {
    return;
  }

  if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
  {
    uint32_t capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    uint32_t overflows = s_ic_overflows;
    s_ic_overflows = 0U;

    if (!s_ic_has_first_edge)
    {
      s_ic_last_capture = capture;
      s_ic_has_first_edge = true;
      return;
    }

    uint32_t elapsed_ticks = 0U;
    if (overflows == 0U)
    {
      if (capture >= s_ic_last_capture)
      {
        elapsed_ticks = capture - s_ic_last_capture;
      }
      else
      {
        elapsed_ticks = (HR_TIMER_OVERFLOW_TICKS - s_ic_last_capture) + capture;
      }
    }
    else
    {
      elapsed_ticks = (uint32_t)(((uint64_t)(HR_TIMER_OVERFLOW_TICKS - s_ic_last_capture))
                               + (((uint64_t)(overflows - 1U)) * (uint64_t)HR_TIMER_OVERFLOW_TICKS)
                               + (uint64_t)capture);
    }

    s_ic_last_capture = capture;

    if ((elapsed_ticks >= HR_MIN_PERIOD_US) && (elapsed_ticks <= HR_MAX_PERIOD_US))
    {
      float bpm = 60000000.0f / (float)elapsed_ticks;

      s_hr_period_us = elapsed_ticks;
      s_hr_bpm_raw = bpm;
      s_hr_valid = true;

      if (s_hr_bpm_filtered <= 0.0f)
      {
        s_hr_bpm_filtered = bpm;
      }
      else
      {
        s_hr_bpm_filtered = (HR_EMA_ALPHA * bpm) + ((1.0f - HR_EMA_ALPHA) * s_hr_bpm_filtered);
      }
    }
  }
}

void Sensors_TIM3_PeriodElapsed_Callback(TIM_HandleTypeDef *htim)
{
  if ((s_htim_hr != NULL) && (htim != NULL) && (htim->Instance == s_htim_hr->Instance))
  {
    if (s_ic_has_first_edge)
    {
      s_ic_overflows++;
    }
  }
}
