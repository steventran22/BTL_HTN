/*
 * lcd16x2.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Admin
 */

#include "lcd16x2.h"
#include <stdio.h>

static void LCD_DelayUs(uint32_t us)
{
  /* Dùng DWT nếu có, fallback vòng lặp nhẹ phù hợp mô phỏng */
  volatile uint32_t count = us * 8U;
  while (count > 0U)
  {
    count--;
  }
}

static void LCD_PulseEnable(void)
{
  HAL_GPIO_WritePin(LCD16X2_E_PORT, LCD16X2_E_PIN, GPIO_PIN_SET);
  LCD_DelayUs(2U);
  HAL_GPIO_WritePin(LCD16X2_E_PORT, LCD16X2_E_PIN, GPIO_PIN_RESET);
  LCD_DelayUs(50U);
}

static void LCD_WriteNibble(uint8_t nibble)
{
  HAL_GPIO_WritePin(LCD16X2_D4_PORT, LCD16X2_D4_PIN, (nibble & 0x01U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D5_PORT, LCD16X2_D5_PIN, (nibble & 0x02U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D6_PORT, LCD16X2_D6_PIN, (nibble & 0x04U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D7_PORT, LCD16X2_D7_PIN, (nibble & 0x08U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
  LCD_PulseEnable();
}

static void LCD_SendByte(uint8_t byte, bool is_data)
{
  HAL_GPIO_WritePin(LCD16X2_RS_PORT, LCD16X2_RS_PIN, is_data ? GPIO_PIN_SET : GPIO_PIN_RESET);

  LCD_WriteNibble((uint8_t)((byte >> 4) & 0x0FU));
  LCD_WriteNibble((uint8_t)(byte & 0x0FU));

  if (!is_data && (byte <= 0x02U))
  {
    HAL_Delay(2U);
  }
}

static void LCD_SendCmd(uint8_t cmd)
{
  LCD_SendByte(cmd, false);
}

static void LCD_SendData(char ch)
{
  LCD_SendByte((uint8_t)ch, true);
}

void LCD16X2_Init(void)
{
  HAL_GPIO_WritePin(LCD16X2_RS_PORT, LCD16X2_RS_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_E_PORT, LCD16X2_E_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D4_PORT, LCD16X2_D4_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D5_PORT, LCD16X2_D5_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D6_PORT, LCD16X2_D6_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LCD16X2_D7_PORT, LCD16X2_D7_PIN, GPIO_PIN_RESET);

  HAL_Delay(40U);

  /* Chuỗi khởi tạo chế độ 4-bit chuẩn HD44780 */
  LCD_WriteNibble(0x03U);
  HAL_Delay(5U);
  LCD_WriteNibble(0x03U);
  HAL_Delay(1U);
  LCD_WriteNibble(0x03U);
  HAL_Delay(1U);
  LCD_WriteNibble(0x02U);
  HAL_Delay(1U);

  LCD_SendCmd(0x28U);  // 4-bit, 2 hàng, font 5x8
  LCD_SendCmd(0x0CU);  // Bật hiển thị, tắt con trỏ
  LCD_SendCmd(0x06U);  // Tự tăng địa chỉ con trỏ
  LCD16X2_Clear();
}

void LCD16X2_Clear(void)
{
  LCD_SendCmd(0x01U);
  HAL_Delay(2U);
}

void LCD16X2_SetCursor(uint8_t row, uint8_t col)
{
  uint8_t address = (row == 0U) ? 0x00U : 0x40U;
  if (col < 16U)
  {
    address += col;
  }
  LCD_SendCmd((uint8_t)(0x80U | address));
}

void LCD16X2_Print(const char *str)
{
  if (str == NULL)
  {
    return;
  }

  uint8_t count = 0U;
  while ((*str != '\0') && (count < 16U))
  {
    LCD_SendData(*str);
    str++;
    count++;
  }
}

void LCD16X2_DisplayStatus(const SensorData_t *sensor, const FatigueStatus_t *fatigue)
{
  if ((sensor == NULL) || (fatigue == NULL))
  {
    return;
  }

  const char *st_short = "NORM";
  if (fatigue->level == FATIGUE_WARNING)
  {
    st_short = "WARN";
  }
  else if (fatigue->level == FATIGUE_ALERT)
  {
    st_short = "ALRT";
  }

  int bpm_val = sensor->hr_signal_valid ? (int)(sensor->hr_bpm_filtered + 0.5f) : 0;
  int ang_val = (int)(sensor->head_angle_deg >= 0.0f
                        ? (sensor->head_angle_deg + 0.5f)
                        : (sensor->head_angle_deg - 0.5f));
  char eye_ch = (sensor->eye_state == EYE_STATE_CLOSED) ? 'C' : 'O';

  char line1[17];
  char line2[17];

  /* Dòng 1: Trạng thái & điểm mệt mỏi (tối đa 16 ký tự) */
  snprintf(line1, sizeof(line1), "%-4s S:%3u E:%c  ",
           st_short,
           (unsigned int)fatigue->score,
           eye_ch);

  /* Dòng 2: Nhịp tim & góc đầu */
  snprintf(line2, sizeof(line2), "HR:%3d  ANG:%+3d ",
           bpm_val,
           ang_val);

  LCD16X2_SetCursor(0U, 0U);
  LCD16X2_Print(line1);

  LCD16X2_SetCursor(1U, 0U);
  LCD16X2_Print(line2);
}
