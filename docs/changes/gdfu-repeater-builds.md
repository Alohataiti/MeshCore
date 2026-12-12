# Репитеры с GDFU: OTA и migration-пакеты (T114, ProMicro)

Сборка двух видов пакетов для двух репитеров:

- **OTA** — обычный DFU ZIP с приложением для текущего (Adafruit/OTAFIX) загрузчика;
- **GDFU** — DFU ZIP «приложение + GDFU-загрузчик»: одноразовая миграция, после
  которой узел обновляется по GFSK.

## Матрица артефактов

| Плата | env | OTA | GDFU p1 (433.175) | GDFU p2 (864.1) |
|---|---|---|---|---|
| Heltec T114 | `Heltec_t114_repeater` | `t114_repeater-ota-<ver>.zip` | `t114_repeater-gdfu-p1-<ver>.zip` | `t114_repeater-gdfu-p2-<ver>.zip` |
| ProMicro | `ProMicro_repeater` | `promicro_repeater-ota-<ver>.zip` | `promicro_repeater-gdfu-p1-<ver>.zip` | `promicro_repeater-gdfu-p2-<ver>.zip` |

Артефакты складываются в `out/gdfu/` (gitignored).

## CI

Workflow `.github/workflows/gdfu-repeater-build.yml` запускается на тег `repeater-*`
(и вручную). Он собирает T114/ProMicro для профилей 1/2, кладёт ZIP в артефакты
workflow и прикрепляет их к релизу тега. Клон GDFU-загрузчика кэшируется по
закреплённому коммиту.

## Сборка

```bash
# нужен arm-none-eabi-gcc и platformio в PATH
tools/build-gdfu-migration.sh

# только одна плата / один профиль
BOARDS=t114 PROFILES=1 tools/build-gdfu-migration.sh
```

Скрипт:

1. клонирует `gdfu-bootloader` в `.cache/` на закреплённый коммит;
2. копирует кастомное board-определение `tools/gdfu-boards/promicro_meshcore`;
3. собирает приложение через PlatformIO (OTA `firmware.zip` + `firmware.hex`);
4. собирает загрузчик `GFSK_DFU_REPEATER=1` под профиль 1/2;
5. собирает DFU ZIP: `adafruit-nrfutil genpkg --dev-type 0x0052 --dev-revision 0xADAF --sd-req 0xFFFE --application app.hex --bootloader bl_nosd.hex`.

`0xADAF` — Adafruit unlock code, без него загрузчик не даст обновить bootloader.

## Как применять

**OTA-пакет** — как обычно: узел в DFU (`start ota`), залить `*-ota-*.zip`.

**GDFU-пакет** (миграция):
1. узел в DFU (`start ota`);
2. залить `*-gdfu-p<N>-*.zip` по USB DFU (быстрее) или BLE DFU;
3. после перезагрузки проверить версию загрузчика — должна начинаться с `gdfu-`;
4. дальше обновления — через GDFU-прокси (Heltec V3 / T114 companion bootloader).

Профиль загрузчика (433.175 / 864.1) должен совпадать с профилем прокси. Один
узел — один профиль; пересборка под другой профиль делается тем же скриптом.

## Важно

- **T114** — загрузчик GDFU для этой платы проверен на железе.
- **ProMicro** — board-определение `promicro_meshcore` собрано по пинам нашего
  `variants/promicro/variant.h` (CS 13, DIO1 11, RESET 10, BUSY 16, SCK 12,
  MOSI 14, MISO 15, POWER_EN 21, RXEN 2), но **на железе не проверялось**.
  Перед полевыми работами проверить GFSK-линк.
- Обновление bootloader — single-bank: пропало питание в момент записи → только
  SWD. Делать на USB-питании, сохранить доступ к SWD.
- После миграции BLE DFU исчезает (в GDFU-образе один OTA-транспорт — GFSK);
  USB DFU и `start ota` остаются.
- SoftDevice: наши сборки — `s140 6.1.1`; загрузчик собран с тем же.
