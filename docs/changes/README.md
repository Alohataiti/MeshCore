# Изменения относительно upstream (ветка: south_edition)

Документация изменений кастомной ветки `south_edition` относительно `main` (upstream).

| Файл | Область | Краткое описание |
|------|---------|-----------------|
| [gdfu-repeater-builds.md](gdfu-repeater-builds.md) | `tools/build-gdfu-migration.sh` | OTA и GDFU-пакеты для репитеров T114/ProMicro, профили 433/864 |
| [nrf52-gdfu-ota.md](nrf52-gdfu-ota.md) | `src/helpers/NRF52Board.cpp` | GDFU OTA: ребут в загрузчик и target_id по `start ota` (порт upstream 25f9f38e) |
| [build-minimal-set.md](build-minimal-set.md) | `tools/build-minimal.sh` | 16 архитектурных представителей для быстрой проверки сборок |
| [ux-1.19-decisions.md](ux-1.19-decisions.md) | `src/helpers/ui/companion-new/` | UX-решения: CLOCK остаётся главным, lock только на джойстиках, GPS-замер |
| [upstream-1.19-ui-gaps.md](upstream-1.19-ui-gaps.md) | `src/helpers/ui/companion-new/` | Что из UI 1.19 не портировано: блокировка, 128×64, RTC guard, настройки |
| [upstream-1.19.md](upstream-1.19.md) | `src/helpers/ui/`, `MyMesh.*`, `NodePrefs` | Переход на апстрим 1.19.0: UI-архитектура, MeshEventListener, GPS, безопасность |
| [cyrillic-support.md](cyrillic-support.md) | `src/helpers/ui/`, `variants/*/platformio.ini` | Поддержка кириллицы через `-D CYRILLIC_SUPPORT=1` для всех GFX-дисплеев |
| [ui-task.md](ui-task.md) | `examples/companion_radio/ui-new/UITask.cpp` | Адаптивная раскладка HomeScreen + переработка MsgPreview |
| [heltec-wireless-paper.md](heltec-wireless-paper.md) | `variants/heltec_wireless_paper/` | Новый `WirelessPaperBoard` с корректным измерением батареи |
| [heltec-v4-lorafem.md](heltec-v4-lorafem.md) | `variants/heltec_v4/` | Класс `LoRaFEMControl` — авто-детекция GC1109/KCT8103L (V4.2/V4.3) |
| [build.md](build.md) | `build.sh`, `bin/uf2conv/uf2conv.py`, `git_version.py` | Суффиксы companion-сборок; фикс генерации .uf2 для nRF52; авто-дата билда |
| [eink-clock-page.md](eink-clock-page.md) | `UITask.cpp`, `UITask.h`, display drivers | Страница часов для eInk: крупные часы + inline-просмотр PM без смены экрана |
| [eink-display-rotation.md](eink-display-rotation.md) | `src/helpers/ui/E213Display.cpp`, `src/helpers/ui/E290Display.cpp` | Поддержка `DISPLAY_ROTATION` для eInk-драйверов E213/E290 |
| [firmware-version-convention.md](firmware-version-convention.md) | `git_version.py`, `platformio.ini`, `MyMesh.h` | Версия прошивки с git-хешем и датой; схема `v1.15.1b1` для кастомных сборок |
| [repeater-time-sync.md](repeater-time-sync.md) | `examples/simple_repeater/`, `src/MeshCore.h` | Синхронизация часов ретранслятора через advert-таймстемпы (кворум + медиана) |
| [companion-eink-clock-timesync.md](companion-eink-clock-timesync.md) | `examples/companion_radio/`, `ui-new/UITask.cpp` | Тайм-синк advert'ами в companion + метка источника на CLOCK + фикс PM-оверлея |
| [companion-msg-timesync.md](companion-msg-timesync.md) | `examples/companion_radio/MyMesh.*` | Синхронизация времени companion через таймстемпы личных и публичных сообщений |
| [promicro-power-management.md](promicro-power-management.md) | `variants/promicro/` | Управление питанием nRF52 ProMicro (Phase 1): LPCOMP + VBUS wake |
| [adc-multiplier.md](adc-multiplier.md) | `src/helpers/ESP32Board.h`, `variants/heltec_*/` | Runtime-множитель АЦП для калибровки напряжения батареи ESP32 |
| [companion-cli.md](companion-cli.md) | `examples/companion_radio/MyMesh.*`, `CompanionCLICallbacks.*` | Remote CLI (PM+PIN) и TerminalCLI (канал) для управления companion-нодой без Serial |
| [companion-settings-ui.md](companion-settings-ui.md) | `examples/companion_radio/ui-new/UITask.cpp` | Страница Settings в HomeScreen: CLI Chat, PIN reveal, Timesync, PM CLOK, CLOK DIM — навигация одной кнопкой |
| [companion-clock-oled.md](companion-clock-oled.md) | `examples/companion_radio/ui-new/UITask.cpp` | Страница CLOCK на OLED (size-3 шрифт), PM inline, настройки PM CLOK и CLOK DIM |
| [display-tz.md](display-tz.md) | `variants/*/target.h`, `UITask.cpp` | POSIX часовой пояс для страницы CLOCK; дефолт UTC0 во всех вариантах с дисплеем |
| [companion-t114-clock.md](companion-t114-clock.md) | `examples/companion_radio/ui-new/UITask.cpp`, `src/helpers/ui/ST7789Display.*` | Heltec T114 CLOCK page: V3-compatible scaled clock font, centered date/source, persisted PM CLOCK and CLOCK DIM settings |
