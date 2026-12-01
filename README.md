# Hệ thống vườn thông minh giám sát và điều khiển từ xa (ESP32 + Blynk IoT)

Hệ thống giám sát môi trường vườn trồng và tự động điều khiển **quạt** và **bơm tưới** dựa trên dữ liệu cảm biến, đồng thời cho phép theo dõi, điều khiển từ xa qua **Blynk IoT**. Dự án gồm cả phần **thiết kế phần cứng (Schematic, PCB trên Altium Designer)** và **firmware cho 2 ESP32**.

![Ảnh mạch thực tế](images/hardware.jpg)
<!-- Thay bằng ảnh thật của bạn -->

## Tính năng

- Đo nhiệt độ, độ ẩm không khí (DHT22) và độ ẩm đất (cảm biến analog, ADC).
- Hiển thị thông số và trạng thái thiết bị trên màn hình TFT ST7735 (SPI).
- Chế độ **Tự động**: bật/tắt quạt và bơm theo ngưỡng, có vùng trễ (hysteresis) để relay không đóng ngắt liên tục.
- Chế độ **Thủ công**: bật/tắt quạt, bơm từ xa bằng nút trên app Blynk.
- Chỉnh ngưỡng nhiệt độ và độ ẩm đất ngay trên dashboard.
- An toàn: tự tắt tải nếu ESP2 mất dữ liệu từ ESP1 quá 6 giây.
- Cách ly quang giữa vi điều khiển và tải công suất.

## Kiến trúc hệ thống

```
 DHT22 ──┐                                      ┌── Relay 1 ── Quạt (12V)
 Soil ───┼── ESP1 ══ UART (9600) ══ ESP2 ── opto ┤
 TFT ────┘ (cảm biến + hiển thị)  (điều khiển + WiFi) └── Relay 2 ── Bơm (5V)
                                      │
                                  Blynk Cloud ── App / Web dashboard
```

| Board | Nhiệm vụ |
|---|---|
| **ESP1** | Đọc DHT22, độ ẩm đất; hiển thị TFT; gửi dữ liệu sang ESP2; nhận trạng thái thiết bị từ ESP2 |
| **ESP2** | Nhận dữ liệu qua UART; chạy logic tự động; điều khiển 2 relay; kết nối WiFi và Blynk |

Tách thành 2 board giúp việc đọc cảm biến và hiển thị không bị ảnh hưởng bởi các tác vụ WiFi/IoT.

## Phần cứng

Sơ đồ nguyên lý chia thành 5 khối:

| Khối | Mô tả |
|---|---|
| **Nguồn** | Jack DC → diode 1N5822 chống ngược cực → rail 12V. IC buck **LM2576-5.0** hạ áp 12V → 5V, kèm cuộn 100µH, diode Schottky 1N5822, tụ lọc 100µF (vào) và 1000µF (ra). LED báo nguồn |
| **Xử lý trung tâm** | 2 × ESP32 DevKit cấp 5V qua VIN, tụ 100nF lọc rail 3.3V |
| **Relay** | 2 kênh: tín hiệu → điện trở 330Ω → opto **PC817** → điện trở 1kΩ → transistor **2N2222A** → cuộn relay, diode **1N4007** dập xung ngược. Kênh 1 điều khiển quạt (12V), kênh 2 điều khiển bơm (5V) |
| **Dữ liệu** | DHT22 và cảm biến độ ẩm đất |
| **Hiển thị** | Màn hình TFT 8 chân, giao tiếp SPI |

Sơ đồ nguyên lý: [`hardware/schematic.pdf`](hardware/schematic.pdf)

### Danh sách linh kiện chính

| Linh kiện | Số lượng | Ghi chú |
|---|---|---|
| ESP32 DevKit | 2 | |
| LM2576T-5.0 | 1 | Buck 12V → 5V |
| Cuộn cảm 100µH | 1 | |
| Diode 1N5822 | 2 | Chống ngược cực và freewheeling |
| Tụ 100µF, 1000µF, 104 | | Theo sơ đồ |
| Opto PC817 | 2 | |
| Transistor 2N2222A | 2 | |
| Diode 1N4007 | 2 | Dập xung relay |
| Relay | 2 | Điện áp cuộn 12V và 5V theo sơ đồ |
| DHT22 | 1 | |
| Cảm biến độ ẩm đất (analog) | 1 | |
| TFT ST7735 | 1 | |

### Sơ đồ chân

> Đối chiếu lại với sơ đồ nguyên lý của bạn trước khi nạp code.

**ESP1**

| Chức năng | GPIO |
|---|---|
| DHT22 | 4 |
| Độ ẩm đất (ADC) | 34 |
| TFT SCK / SDA (MOSI) | 18 / 23 |
| TFT CS / A0 (DC) / RST | 5 / 27 / 26 |
| UART RX / TX | 16 / 17 |

**ESP2**

| Chức năng | GPIO |
|---|---|
| signal_1 (relay quạt) | 25 |
| signal_2 (relay bơm) | 26 |
| UART RX / TX | 16 / 17 |

UART nối chéo: TX của board này vào RX của board kia, và **hai board phải chung GND**.

## Giao thức UART

Tốc độ 9600 baud, dữ liệu dạng chuỗi kết thúc bằng ký tự xuống dòng `\n`.

| Hướng | Định dạng | Ví dụ |
|---|---|---|
| ESP1 → ESP2 | `T:<nhiệt độ>,H:<độ ẩm KK>,S:<độ ẩm đất %>` | `T:28.5,H:70.2,S:45` |
| ESP2 → ESP1 | `F:<quạt>,P:<bơm>,M:<tự động>` | `F:1,P:0,M:1` |

## Cấu hình Blynk

Tạo Template trên [Blynk Console](https://blynk.cloud) với các Datastream:

| Virtual Pin | Chức năng | Kiểu |
|---|---|---|
| V0 | Nhiệt độ | Double |
| V1 | Độ ẩm không khí | Double |
| V2 | Độ ẩm đất | Integer |
| V3 | Nút quạt (chế độ thủ công) | Integer 0/1 |
| V4 | Nút bơm (chế độ thủ công) | Integer 0/1 |
| V5 | Chế độ Tự động | Integer 0/1 |
| V6 | Ngưỡng nhiệt độ bật quạt | Double |
| V7 | Ngưỡng độ ẩm đất bật bơm | Integer |

## Cài đặt và nạp code

1. Cài **Arduino IDE** và thêm board **ESP32** (Boards Manager).
2. Cài thư viện: `DHT sensor library`, `Adafruit GFX Library`, `Adafruit ST7735 and ST7789 Library`, `Blynk`.
3. Mở `firmware/ESP1_Sensor_Display/ESP1_Sensor_Display.ino`, kiểm tra chân và hiệu chỉnh cảm biến đất, nạp cho ESP1.
4. Mở `firmware/ESP2_Control_Blynk/ESP2_Control_Blynk.ino`, điền `BLYNK_TEMPLATE_ID`, `BLYNK_AUTH_TOKEN`, tên và mật khẩu WiFi, nạp cho ESP2.
5. Cấp nguồn 12V cho mạch và theo dõi trên Serial Monitor (115200 baud) hoặc dashboard Blynk.

### Hiệu chỉnh cảm biến độ ẩm đất

Đọc giá trị ADC khi cảm biến để ngoài không khí (khô) và khi nhúng nước (ướt), rồi sửa trong `ESP1_Sensor_Display.ino`:

```cpp
#define SOIL_DRY  3500
#define SOIL_WET  1500
```

## Logic điều khiển tự động

- **Quạt:** bật khi nhiệt độ > ngưỡng, tắt khi nhiệt độ < ngưỡng − 1 °C.
- **Bơm:** bật khi độ ẩm đất < ngưỡng, tắt khi độ ẩm đất > ngưỡng + 5 %.
- Mất dữ liệu từ ESP1 quá 6 giây: tắt cả quạt và bơm.

Giá trị mặc định: ngưỡng nhiệt độ 32 °C, ngưỡng độ ẩm đất 40 %. Có thể chỉnh trên Blynk.

## Cấu trúc thư mục

```
├── firmware/
│   ├── ESP1_Sensor_Display/ESP1_Sensor_Display.ino
│   └── ESP2_Control_Blynk/ESP2_Control_Blynk.ino
├── hardware/
│   ├── schematic.pdf
│   └── altium/        # Schematic, PCB
├── images/            # Ảnh mạch, PCB, dashboard Blynk
└── README.md
```

## Hình ảnh

| Sơ đồ nguyên lý | PCB | Dashboard Blynk |
|---|---|---|
| ![schematic](images/schematic.png) | ![pcb](images/pcb.png) | ![blynk](images/blynk.png) |

## Kết quả

- [Mô tả kết quả thật: hệ thống chạy ổn định bao lâu, độ trễ cập nhật, ngưỡng đã thử...]
- Video demo: [thêm link]

## Hướng phát triển

- Thêm cảnh báo/thông báo Blynk khi vượt ngưỡng.
- Hẹn giờ tưới theo lịch.
- Thêm giới hạn thời gian chạy tối đa cho bơm.
- Ghi dữ liệu lịch sử và phân tích xu hướng.

## Tác giả

**Mai Văn Hải** — Sinh viên Công nghệ kỹ thuật Điện – Điện tử, PTIT
GitHub: [github.com/maihai29](https://github.com/maihai29) · Email: maivanhai29072004@gmail.com
