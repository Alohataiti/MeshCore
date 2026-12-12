# Апстрим MeshCore 1.19.0: что нового и что перенесено

База: `meshcore-dev/MeshCore` `companion-v1.19.0` (3 декабря 2026, commit `a2921870`).
Предыдущая база форка — `companion-v1.18.0` (`81dbae59`). Разница: **301 коммит
(190 без merge), 410 файлов, +12 013/−2 140**.

Версия форка после обновления: `v1.19.0b1`.

## Что нового в 1.19

### UI

- `UITask` вынесен из `examples/*/ui-*` в `src/helpers/ui/`: общие
  `AbstractUITask`/`BaseUITask`, отдельные каталоги `companion-new`, `companion-orig`,
  `companion-tiny`, `server`. UI стал частью варианта платы.
- Унифицированы конструкторы UI, `interface_manager` передаётся через `begin()`.
- Блокировка кнопок и джойстика в `UITask`, компактные часы 128×64 с RTC-guard,
  минутное обновление e-ink, скрытие BLE-экрана без BLE, параметры e-ink в CLI.
- Часовой пояс хранится как float — получасовые зоны.

### GPS

- Новый слой драйверов `GpsDriver`/`NmeaGpsDriver`, автоопределение baud.
- `GpsGuard` — антиспуфинг позиции и времени (fence, отбрасывание 2D, проверка дат).
- Правила периодического захвата, `gps firstfix` (1 ч по умолчанию), новый CLI
  (`fix`, `status`, `once`, `fix_stats`), кэш последнего фикса, time sync по RAK I2C.

### Безопасность

- Read-only пароль `ro.password` для репитеров и сенсоров: логины в RAM, не в ACL.
- Фикс «логин с новой identity сносит админа», учёт shared-password и eviction.
- Закрыты переполнения буферов CLI-ответов и `sensor list`, терминирование имён
  контактов, null-`_serial` guard, обход CC310-мьютекса, дроп пакетов без CRC.

### Железо

- Heltec MeshPocket V2 (PowerBank UI, 8 МГц SPI), Heltec RC52 (энкодер),
  ST Nucleo-WL55JC1, LilyGO T3 STM32, RAK3401 (авто-сон SX1262), RAK16000 (INA219),
  DFRobot LoRaWAN ESP32-S3, SenseCAP T1000-E (sensor mode), Solar P1 Pro LED.

### Протокол и companion

- GroupData: MeshTrax `0170`, Road Events `0150`, Knit `0160`.
- mDNS, `ble.name`, `adc.multiplier` в CLI, buzzer CLI, `loc`, `ui.auto_off_keep_msgs`,
  история min/max/avg у репитеров, скрытие координат до фикса.
- `FIRMWARE_VER_CODE` остался `14` — совместимость с приложениями сохраняется.

### Радио и KISS

- RadioLib 7.8.1, boosted RX gain + AGC reset (KISS protocol v2), FEM gain через
  `radio.fem`, LR2021 standby.

## Как перенесено в south_edition

- UI-файлы переехали в `src/helpers/ui/companion-new/` и посажены на
  `AbstractUITask`/`MeshEventListener`; наши экраны (CLOCK, Settings, e-ink,
  RU-локализация, Cyr2Lat, comms switching, LowBatteryGuard) сохранены.
- `MyMesh::Listener` заменён на `MeshEventListener`; наши колбэки
  (`onShowMessage`, `onMessageSent`, `onAppConnection`, `onStatusChanged`) добавлены
  в общий интерфейс.
- `NodePrefs` остался единым классом (один на все роли) и дополнен полями 1.19
  (`ble_name`, `GpsPrefs`, `ui_max_partial`, `ui_nd_name`, guard-поля и т.д.).
- `UITask` по-прежнему создаётся в `examples/companion_radio/main.cpp`; серверные
  роли берут `ui_task` из `variants/<board>/ui-other/target.cpp`.
- Сохранены наши `WITH_COMMS_SWITCHING`, `WITH_ESP32_POWER_SAVING`, `_ps`-ядра,
  асинхронный e-ink, страницы CLOCK/Settings/GPS/поиска ретрансляторов.

## Проверено сборкой

- `heltec_v4_companion_radio_ble` — ESP32, OLED.
- `Heltec_E213_companion_radio_ble` — e-ink, асинхронный драйвер.
- `Heltec_v3_repeater` — серверный UI, ESP32.

## Известные ограничения

- Часть новых UI-фич 1.19 (джойстик, компактные часы 128×64) не портирована —
  наш UI их пока не использует.
- Платформенные env, которых нет в проверенном наборе, требуют отдельной сборки.
