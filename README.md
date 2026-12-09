# Hệ thống Giám sát và Cảnh báo Buồn ngủ, Mệt mỏi cho Tài xế 

[![MCU](https://img.shields.io/badge/MCU-STM32F103C6-03234B?logo=stmicroelectronics)](https://www.st.com/resource/en/datasheet/stm32f103c6.pdf)
[![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS%20V10.0.1-green)](https://www.freertos.org/)
[![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-blue)](https://www.st.com/en/development-tools/stm32cubeide.html)
[![Simulation](https://img.shields.io/badge/Simulation-Proteus-orange)]()


---

## 1. Giới thiệu

Dự án thiết kế và mô phỏng hệ thống nhúng thời gian thực giám sát dấu hiệu buồn ngủ/mệt mỏi của tài xế trên vi điều khiển **STM32F103C6** vận hành trên nhân **FreeRTOS**. Hệ thống thu thập đồng thời 3 tín hiệu sinh lý – hành vi (trạng thái nhắm mắt, góc nghiêng/gục đầu và nhịp tim), áp dụng bộ lọc khử nhiễu, chấm điểm mệt mỏi theo thang $0 \div 100$ và kích hoạt cảnh báo đa kênh qua **LED**, **Buzzer**, **LCD 16×2** và **UART**.

- **Mã nguồn (GitHub):** [https://github.com/steventran22/BTL-HTN](https://github.com/steventran22/BTL_HTN)
- **Video mô phỏng Proteus:** [Xem trên Google Drive](https://drive.google.com/file/d/191C1GNhri5IEpkWDskZBD0Bpntd31BHZ/view?usp=sharing)

---

## 2. Kiến trúc hệ thống & FreeRTOS

Hệ thống chạy ở tần số **SYSCLK = 64 MHz** (HSI 8 MHz qua PLL $\times 16$), sử dụng **FreeRTOS V10.0.1** với lập lịch ưu tiên chiếm quyền (`configUSE_PREEMPTION = 1`), chu kỳ tick **1000 Hz** (`SysTick`), Heap động **4096 bytes** (Idle Task cấp phát tĩnh) và tách riêng **TIM2** làm HAL Timebase (1 ms).

### Phân rã tác vụ (Tasks) và Hàng đợi (Mailbox Queues)

```text
[TIM3 IC / ADC1 / PB0] ──▶ Task_Sensors (Prio: Idle+3, 50ms)
                                │  xQueueOverwrite (s_sensor_queue)
                                ▼
                           Task_Fatigue (Prio: Idle+2, Event-driven)
                                │  xQueueOverwrite (s_alert_queue)
                                ▼
                           Task_AlertOutput (Prio: Idle+1, 50ms) ──▶ [LED / Buzzer / LCD / UART]
```

| Tác vụ | Ưu tiên | Stack | Chu kỳ / Kích hoạt | Chức năng chính |
| :--- | :--- | :---: | :--- | :--- |
| `Task_Sensors` | `tskIDLE_PRIORITY + 3` | 192 words | Định kỳ 50 ms (`vTaskDelay`) | Đọc nút nhấn mắt (chống dội 30 ms), lấy mẫu `ADC1` góc đầu (20 Hz), chụp snapshot nhịp tim an toàn ngắt từ `TIM3`, ghi đè vào `s_sensor_queue`. |
| `Task_Fatigue` | `tskIDLE_PRIORITY + 2` | 192 words | Chờ hàng đợi (`portMAX_DELAY`) | Nhận `SensorData_t`, tích lũy thời gian bất thường, tính điểm $0 \div 100$, cập nhật máy trạng thái FSM, đóng gói `AlertPacket_t` ghi đè vào `s_alert_queue`. |
| `Task_AlertOutput` | `tskIDLE_PRIORITY + 1` | 256 words | Định kỳ 50 ms (`vTaskDelay`) | Rút gói tin mới nhất (non-blocking), điều khiển LED, Buzzer, làm tươi LCD 16×2 (mỗi 200 ms) và gửi log UART (mỗi 500 ms hoặc tức thời khi đổi trạng thái). |

---

## 3. Phân công chân phần cứng (STM32F103C6)

| Chân MCU | Ngoại vi / Chức năng | Kết nối mô phỏng (Proteus) | Mô tả |
| :--- | :--- | :--- | :--- |
| `PA2` | `ADC1_IN2` | Biến trở `RV1` (1 kΩ, +3.3 V – GND) | Mô phỏng góc cúi/ngửa đầu ($-45^\circ \dots +45^\circ$, hiệu chuẩn `ADC_MAX_COUNTS = 2702.0`, lọc EMA $\alpha = 0.30$). |
| `PA6` | `TIM3_CH1` | Nguồn xung vuông (Pulse Generator) | Input Capture cạnh lên (1 µs/tick, NVIC 5) đo nhịp tim ($20 \div 300\text{ BPM}$, lọc EMA $\alpha = 0.25$). |
| `PA9` / `PA10` | `USART1_TX` / `RX` | Virtual Terminal | Xuất nhật ký trạng thái (115200 baud, 8N1). |
| `PB0` | `GPIO_Input` (Pull-up) | Nút nhấn `Button1` nối GND | Mô phỏng trạng thái mắt (nhấn = `CLOSED`, thả = `OPEN`, debounce 30 ms). |
| `PB1` | `GPIO_Output` | LED đỏ `D2` (qua trở 220 Ω) | Đèn báo trạng thái cảnh báo (tích cực mức cao). |
| `PB2` | `GPIO_Output` | Còi `BUZ1` (Buzzer) | Còi báo động (tích cực mức cao). |
| `PB10` – `PB15` | `GPIO_Output` | LCD 16×2 (`LM016L`, chế độ 4-bit) | `RS=PB10`, `E=PB11`, `D4..D7=PB12..PB15` (`RW` và `VEE` nối GND). |

---

## 4. Thuật toán đánh giá mệt mỏi & Mức cảnh báo

- **Tích lũy bất đối xứng:** Thời gian nhắm mắt ($T_{eye}$) và thời gian lệch đầu $|\theta| \ge 20^\circ$ ($T_{head}$) tăng tuyến tính theo $\Delta t$ khi bất thường và xả nhanh gấp đôi ($2\Delta t$) khi hồi phục.
- **Nhịp tim nền (Baseline):** Chốt nhịp tim hợp lệ đầu tiên làm chuẩn; giảm $\ge 20\%$ cộng `+10` điểm, giảm $\ge 30\%$ cộng `+20` điểm (chỉ cộng điểm bổ trợ, không tự kích hoạt cảnh báo).

| Trạng thái | Điều kiện kích hoạt | Hiển thị LCD | Đèn LED (`PB1`) | Còi Buzzer (`PB2`) |
| :--- | :--- | :---: | :--- | :--- |
| **`NORMAL`** | $S < 40$, không vi phạm ngưỡng thời gian | `NORM` | Tắt | Tắt |
| **`WARNING`** | $T_{eye} \ge 1.5\text{ s}$ hoặc $T_{head} \ge 1.5\text{ s}$ hoặc $S \ge 40$ | `WARN` | Nháy 2 Hz (500 ms, duty 50%) | Bíp 1 Hz (1000 ms, duty 10%) |
| **`ALERT`** | $T_{eye} \ge 3.0\text{ s}$ hoặc $T_{head} \ge 2.0\text{ s}$ hoặc $S \ge 75$ | `ALRT` | Sáng liên tục (duty 100%) | Kêu dồn 2.5 Hz (400 ms, duty 75%) |

---

## 5. Cấu trúc mã nguồn chính

```text
Core/
├── Inc/
│   ├── FreeRTOSConfig.h      # Cấu hình nhân FreeRTOS (1000 Hz, Heap 4096 B, NVIC)
│   ├── alert_config.h        # Định nghĩa chân GPIO, chu kỳ LCD (200 ms) & UART (500 ms)
│   ├── freertos_app.h        # Khai báo khởi tạo tác vụ và hàng đợi ứng dụng
│   ├── sensors_module.h      # Cấu trúc SensorData_t và API cảm biến
│   ├── fatigue_evaluator.h   # Cấu trúc FatigueStatus_t và API đánh giá mệt mỏi
│   ├── alert_output.h        # API điều khiển LED, Buzzer, LCD và log UART
│   └── lcd16x2.h             # Driver LCD HD44780 chế độ 4-bit
└── Src/
    ├── main.c                # Khởi tạo clock 64 MHz, ngoại vi, gọi AppRTOS_Init & osKernelStart
    ├── freertos_app.c        # Hiện thực Task_Sensors, Task_Fatigue, Task_AlertOutput & 2 Queue
    ├── freertos.c            # Cấp phát bộ nhớ tĩnh cho Idle Task
    ├── stm32f1xx_hal_timebase_tim.c # Cấu hình TIM2 làm HAL Timebase 1 ms
    ├── sensors_module.c      # Đo nhịp tim TIM3 IC, đọc ADC1, lọc EMA, chống dội nút nhấn
    ├── fatigue_evaluator.c   # Thuật toán tích lũy, tính điểm 0..100 và FSM 3 mức
    ├── alert_output.c        # Điều phối LED, Buzzer, LCD và định dạng chuỗi UART
    └── lcd16x2.c             # Giao tiếp phần cứng LCD 16x2 4-bit
```

---

## 6. Hướng dẫn biên dịch và chạy mô phỏng

1. **Biên dịch firmware (STM32CubeIDE):**
   - Import dự án vào STM32CubeIDE.
   - Bật xuất tệp `.hex` trong *Project Properties → C/C++ Build → Settings → MCU Post build outputs → Convert to Intel Hex file*.
   - Nhấn **Build** để tạo tệp `.hex` trong thư mục `Debug/`.
2. **Chạy mô phỏng trên Proteus:**
   - Mở tệp sơ đồ nguyên lý Proteus của dự án.
   - Click đúp vào vi điều khiển `STM32F103C6`, trỏ **Program File** tới tệp `.hex` vừa biên dịch và đặt **Crystal Frequency** = `64MHz`.
   - Cấu hình **Virtual Terminal**: `115200` baud, `8` data bits, `None` parity, `1` stop bit.
   - Đặt trạng thái khởi động: nguồn xung nhịp tim `1.2 Hz` (~72 BPM), biến trở góc đầu ở `50%` ($0^\circ$) và nút nhấn mắt ở trạng thái thả, sau đó nhấn **Run**.
                                         ├──► LED (PB1) & Buzzer (PB2)
                                         ├──► LCD 16x2 (PB10..PB15)
                                         └──► UART1 Log (PA9, 115200 bps)
