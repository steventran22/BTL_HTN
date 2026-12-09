/*
 * alert_output.c
 *
 *  Created on: Nov 29, 2026
 *      Author: Admin
 */

#include "alert_output.h"
#include "lcd16x2.h"
#include <stdio.h>
#include <string.h>

static UART_HandleTypeDef *s_huart = NULL;
static uint32_t s_last_uart_ms = 0U;
static uint32_t s_last_lcd_ms = 0U;
static FatigueLevel_t s_prev_level = FATIGUE_NORMAL;

static void Write_Led(bool on)
{
  GPIO_PinState state;
  if (ALERT_LED_ACTIVE_HIGH != 0U)
  {
    state = on ? GPIO_PIN_SET : GPIO_PIN_RESET;
  }
  else
  {
    state = on ? GPIO_PIN_RESET : GPIO_PIN_SET;
  }
  HAL_GPIO_WritePin(ALERT_LED_PORT, ALERT_LED_PIN, state);
}

static void Write_Buzzer(bool on)
{
  GPIO_PinState state;
  if (ALERT_BUZZER_ACTIVE_HIGH != 0U)
  {
    state = on ? GPIO_PIN_SET : GPIO_PIN_RESET;
  }
  else
  {
    state = on ? GPIO_PIN_RESET : GPIO_PIN_SET;
  }
  HAL_GPIO_WritePin(ALERT_BUZZER_PORT, ALERT_BUZZER_PIN, state);
}

static void Update_Led_And_Buzzer(uint32_t now_ms, FatigueLevel_t level)
{
  if (level == FATIGUE_NORMAL)
  {
    Write_Led(false);
    Write_Buzzer(false);
  }
  else if (level == FATIGUE_WARNING)
  {
    bool buz_on = ((now_ms % 1000U) < 100U);
    bool led_on = ((now_ms % 500U) < 250U);

    Write_Led(led_on);
    Write_Buzzer(buz_on);
  }
  else /* FATIGUE_ALERT */
  {
    bool buz_on = ((now_ms % 400U) < 300U);

    Write_Led(true);
    Write_Buzzer(buz_on);
  }
}

static const char* Level_To_String(FatigueLevel_t level)
{
  switch (level)
  {
    case FATIGUE_WARNING: return "WARNING";
    case FATIGUE_ALERT:   return "ALERT";
    case FATIGUE_NORMAL:
    default:              return "NORMAL";
  }
}

static void Send_Uart_Log(uint32_t now_ms,
                          const SensorData_t *sensor,
                          const FatigueStatus_t *fatigue)
{
  if ((s_huart == NULL) || (sensor == NULL) || (fatigue == NULL))
  {
    return;
  }

  char buf[224];
  int bpm_int = (int)(sensor->hr_bpm_filtered + 0.5f);
  int angle_int = (int)(sensor->head_angle_deg >= 0.0f
                          ? (sensor->head_angle_deg + 0.5f)
                          : (sensor->head_angle_deg - 0.5f));

  int len = snprintf(buf, sizeof(buf),
                     "t=%lums | state=%s | score=%u | BPM=%d (v=%u) | ang=%d deg | eye=%s\r\n",
                     (unsigned long)now_ms,
                     Level_To_String(fatigue->level),
                     (unsigned int)fatigue->score,
                     bpm_int,
                     (unsigned int)(sensor->hr_signal_valid ? 1U : 0U),
                     angle_int,
                     (sensor->eye_state == EYE_STATE_CLOSED) ? "CLOSED" : "OPEN");

  if (len > 0)
  {
    uint16_t tx_len = (len < (int)sizeof(buf)) ? (uint16_t)len : (uint16_t)(sizeof(buf) - 1U);
    HAL_UART_Transmit(s_huart, (uint8_t *)buf, tx_len, 20U);
  }
}

void AlertOutput_Init(UART_HandleTypeDef *huart_log)
{
  s_huart = huart_log;
  s_last_uart_ms = 0U;
  s_last_lcd_ms = 0U;
  s_prev_level = FATIGUE_NORMAL;

  Write_Led(false);
  Write_Buzzer(false);

  LCD16X2_Init();
  LCD16X2_SetCursor(0U, 0U);
  LCD16X2_Print("FATIGUE MONITOR ");
  LCD16X2_SetCursor(1U, 0U);
  LCD16X2_Print("SYSTEM READY    ");
}

void AlertOutput_Update(uint32_t now_ms,
                        const SensorData_t *sensor,
                        const FatigueStatus_t *fatigue)
{
  if ((sensor == NULL) || (fatigue == NULL))
  {
    return;
  }

  Update_Led_And_Buzzer(now_ms, fatigue->level);

  bool level_changed = (fatigue->level != s_prev_level);

  if (level_changed || ((now_ms - s_last_lcd_ms) >= LCD16X2_REFRESH_MS))
  {
    s_last_lcd_ms = now_ms;
    LCD16X2_DisplayStatus(sensor, fatigue);
  }

  if (level_changed || ((now_ms - s_last_uart_ms) >= ALERT_UART_PERIOD_MS))
  {
    s_last_uart_ms = now_ms;
    s_prev_level = fatigue->level;
    Send_Uart_Log(now_ms, sensor, fatigue);
  }
}
