# Минимальный набор сборок (архитектурные представители)

Цель — за разумное время проверить все архитектурные ветки прошивки: платформы,
дисплеи, роли и транспорт. Полный список env (~667) для этого не нужен.

Запуск: `tools/build-minimal.sh` (последовательно) или по одному
`pio run -e <env>`.

| # | Класс | env | Что покрывает |
|---|-------|-----|----------------|
| 1 | ESP32 Xtensa + OLED + BLE | `Heltec_v3_companion_radio_ble` | базовый companion, SSD1306, BLE |
| 2 | ESP32-S3 + TFT | `heltec_v4_tft_companion_radio_ble` | ST7789, цветной UI |
| 3 | ESP32 + e-ink (async) | `Heltec_E213_companion_radio_ble` | GxEPD/async e-ink |
| 4 | ESP32 + WiFi | `heltec_v4_companion_radio_wifi` | WiFi-транспорт |
| 5 | ESP32 + ESP-NOW | `Generic_ESPNOW_comp_radio_usb` | ESP-NOW без LoRa |
| 6 | ESP32 generic + E22 SX1262 | `Generic_E22_sx1262_repeater` | devkit + E22, server UI |
| 7 | ESP32 generic + E22P | `Generic_E22P_sx1262_repeater` | E22P (RX patch/boosted gain) |
| 8 | ESP32-C3 | `heltec_rc32_companion_radio_ble` | RISC-V, C3 |
| 9 | nRF52 + TFT | `Heltec_t114_companion_radio_ble` | nRF52840 + ST7789 |
| 10 | nRF52 без экрана | `ProMicro_companion_radio_ble` | nRF52 без дисплея |
| 11 | STM32 | `nucleo_wl55jc_companion_radio_usb` | STM32, USB |
| 12 | RP2040 | `PicoW_companion_radio_ble` | RP2040 |
| 13 | Server UI | `Heltec_v3_repeater` | `src/helpers/ui/server` |
| 14 | Room server | `Heltec_v3_room_server` | room server роль |
| 15 | Sensor | `Heltec_v3_sensor` | sensor роль |
| 16 | KISS modem | `Heltec_v3_kiss_modem` | отдельный example |

## Статус

Все 16 собираются на 2026-12-12 (коммит `28d9e059`). Найденные при прогоне
ошибки и фиксы — в истории коммитов `[OS] build:`.
