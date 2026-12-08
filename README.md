# Hệ thống Đèn Giao Thông 2 Tuyến Đường — XNUCLEO-F103RB (CO3009)

Bài tập lớn môn Vi xử lý – Vi điều khiển (CO3009) trên kit XNUCLEO-F103RB (STM32F103RB) kết hợp Grove Shield, 2 module đèn giao thông 2 bit, 4 nút nhấn, cảm biến nhiệt độ/độ ẩm DHT20 và LCD 16x2 I2C, điều phối bằng bộ lập lịch hợp tác O(1).

## Cấu trúc thư mục

```text
SourceCode/
├── Core/
│   ├── Inc/                    # Header cho driver, scheduler, timer và các FSM
│   ├── Src/                    # Source C ứng dụng và HAL/MSP/IT
│   └── Startup/
│       └── startup_stm32f103xb.s
├── Drivers/                    # STM32F1xx HAL và CMSIS
├── tests/
│   ├── stm32f1xx_hal.h         # HAL stub cho kiểm thử trên máy
│   └── test_project_x.c        # Bộ unit & integration test
├── build.py                    # Script biên dịch bằng arm-none-eabi-gcc
├── STM32F103RBTX_FLASH.ld
└── XNUCLEO_F103RB_IOC_Config.txt
```

## Tóm tắt phần cứng

- **Đèn giao thông**: Tuyến 1 dùng `PB3` (`TL1_A`), `PB5` (`TL1_B`); Tuyến 2 dùng `PB4` (`TL2_A`), `PB10` (`TL2_B`). Mã 2-bit module ACLAB_HCMUT: `00` = Tắt, `01` = Vàng, `10` = Xanh, `11` = Đỏ.
- **Nút nhấn (Active-LOW, pull-up)**: `PA8` (`BTN_1`), `PA9` (`BTN_2`), `PC7` (`BTN_3`), `PB6` (`BTN_4`) và nút `PC13` (`USER`) trên board.
- **I2C1 (100 kHz)**: remap sang `PB8` (`SCL`) và `PB9` (`SDA`), gạt mức logic trên shield về `3V3`. DHT20 địa chỉ `0x38`; LCD 16x2 PCF8574 tự dò theo thứ tự `0x27`, `0x3F`, `0x21`.
- **TIM2**: ngắt định kỳ 10 ms (100 Hz) làm nhịp tick cho scheduler.

## Biên dịch và nạp firmware

Biên dịch trực tiếp bằng `arm-none-eabi-gcc`:

```bash
python build.py            # Build firmware chính -> Build/ProjectX.{elf,hex,bin,map}
python build.py --hw-test  # Build chế độ test phần cứng (HW_TEST_MODE=1)
python build.py --debug    # Build với -O0 -g3
```

Nếu dùng STM32CubeIDE, có thể tạo project cho `NUCLEO-F103RB`, cấu hình chân theo [XNUCLEO_F103RB_IOC_Config.txt](XNUCLEO_F103RB_IOC_Config.txt) và dùng thư mục `Core/` hiện có.

## Chạy kiểm thử trên máy (Host GCC + UBSan)

```bash
gcc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -DPROJECT_X_HOST_TEST \
    -Itests -ICore/Inc tests/test_project_x.c \
    Core/Src/{sch_port,scheduler,software_timer,button,traffic_light,dht20,lcd,global,fsm_automatic,fsm_manual,fsm_tuning,fsm_display}.c \
    -o /tmp/test_project_x && /tmp/test_project_x
```

## Chức năng nút nhấn

| Nút | Tự động (`AUTO`) | Bằng tay (`MANUAL`) | Chỉnh thời gian (`TUNING`) |
|---|---|---|---|
| **BTN_1 (D7)** | Sang `MANUAL` (All Red) | Sang `TUNING` (Vàng nháy) | Hủy thay đổi, về `AUTO` |
| **BTN_2 (D8)** | Đọc lại DHT20 | Chuyển pha kế tiếp | Tăng `+1s` (giữ để lặp) |
| **BTN_3 (D9)** | — | Bật/tắt Vàng nháy 2 Hz | Giảm `-1s` (giữ để lặp) |
| **BTN_4 (D10)** | — | Dừng khẩn cấp `ALL RED` | Chọn `RED → GRN → AMB → Lưu` |
| **USER (PC13)** | Về pha đầu `AUTO` | Về `AUTO` | Hủy thay đổi, về `AUTO` |
