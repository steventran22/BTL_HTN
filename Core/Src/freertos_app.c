/*
 * freertos_app.c
 *
 *  Created on: Dec 7, 2026
 *      Author: Admin
 */

#include "freertos_app.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdbool.h>

typedef struct
{
  SensorData_t    sensor;
  FatigueStatus_t fatigue;
} AlertPacket_t;

static QueueHandle_t s_sensor_queue = NULL;
static QueueHandle_t s_alert_queue  = NULL;

static void Task_Sensors(void *argument)
{
  (void)argument;
  SensorData_t sensor_data;

  for (;;)
  {
    uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    Sensors_Update(now_ms, &sensor_data);

    if (s_sensor_queue != NULL)
    {
      (void)xQueueOverwrite(s_sensor_queue, &sensor_data);
    }

    vTaskDelay(pdMS_TO_TICKS(50U));
  }
}

static void Task_Fatigue(void *argument)
{
  (void)argument;
  SensorData_t sensor_data;
  FatigueStatus_t fatigue_status;

  for (;;)
  {
    if ((s_sensor_queue != NULL) &&
        (xQueueReceive(s_sensor_queue, &sensor_data, portMAX_DELAY) == pdPASS))
    {
      Fatigue_Evaluate(&sensor_data, &fatigue_status);

      if (s_alert_queue != NULL)
      {
        AlertPacket_t pkt;
        pkt.sensor  = sensor_data;
        pkt.fatigue = fatigue_status;
        (void)xQueueOverwrite(s_alert_queue, &pkt);
      }
    }
  }
}

static void Task_AlertOutput(void *argument)
{
  (void)argument;
  AlertPacket_t pkt;
  AlertPacket_t latest_pkt;
  bool has_pkt = false;

  for (;;)
  {
    if (s_alert_queue != NULL)
    {
      while (xQueueReceive(s_alert_queue, &latest_pkt, 0U) == pdPASS)
      {
        pkt = latest_pkt;
        has_pkt = true;
      }
    }

    if (has_pkt)
    {
      uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
      AlertOutput_Update(now_ms, &pkt.sensor, &pkt.fatigue);
    }

    vTaskDelay(pdMS_TO_TICKS(50U));
  }
}

void AppRTOS_Init(TIM_HandleTypeDef *htim_hr,
                 ADC_HandleTypeDef *hadc_angle,
                 UART_HandleTypeDef *huart_log)
{
  Sensors_Init(htim_hr, hadc_angle);
  Fatigue_Init();
  AlertOutput_Init(huart_log);

  s_sensor_queue = xQueueCreate(1U, sizeof(SensorData_t));
  s_alert_queue  = xQueueCreate(1U, sizeof(AlertPacket_t));

  if ((s_sensor_queue != NULL) && (s_alert_queue != NULL))
  {
    (void)xTaskCreate(Task_Sensors,     "Sensors", 192U, NULL, tskIDLE_PRIORITY + 3U, NULL);
    (void)xTaskCreate(Task_Fatigue,     "Fatigue", 192U, NULL, tskIDLE_PRIORITY + 2U, NULL);
    (void)xTaskCreate(Task_AlertOutput, "Alert",   256U, NULL, tskIDLE_PRIORITY + 1U, NULL);
  }
}
