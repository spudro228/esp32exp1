# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ESP32 метеостанция с OLED дисплеем и датчиком DHT11. ESP-IDF v5.2, сборка в Docker.

**Текущий статус:** Этап 1 (OLED Hello World) - код написан, ожидает тестирования на железе.

## Current Progress

### Этап 1: OLED SSD1306 ✅ КОД ГОТОВ
- [x] Библиотека `components/ssd1306/` добавлена
- [x] `main/main.c` - выводит "Hello World" на OLED
- [ ] Тестирование на железе

### Этап 2: DHT11 (не начат)
- [ ] Добавить библиотеку DHT
- [ ] Чтение температуры/влажности

### Этап 3: Метеостанция (не начат)
- [ ] Объединить OLED + DHT11
- [ ] Красивый интерфейс с uptime

**Полный план:** см. `PLAN.md`

## Hardware Setup

```
ESP32              SSD1306 OLED       DHT11 (этап 2)
─────              ────────────       ──────────────
3V3  ────────────→ VCC
3V3  ──────────────────────────────→ VCC (+)
GND  ────────────→ GND
GND  ──────────────────────────────→ GND (G)
GPIO21 ──────────→ SDA
GPIO22 ──────────→ SCL
GPIO4  ────────────────────────────→ DATA (S)
```

## Build & Flash Commands

```bash
# ВАЖНО: После изменения Kconfig или добавления компонентов
make fullclean

# Настройка (RESET GPIO = -1 для OLED без пина reset)
make menuconfig

# Сборка
make build

# Прошивка
make flash PORT=/dev/cu.usbserial-XXX

# Монитор (Ctrl+] для выхода)
make monitor PORT=/dev/cu.usbserial-XXX
```

## Architecture

```
Docker (espressif/idf:v5.2)          macOS Host
├── ESP-IDF toolchain          ──>   esptool.py (flashing)
├── CMake build system               pyserial (monitor)
└── idf.py build                     USB to ESP32
```

## Project Structure

```
esp32exp1/
├── components/
│   └── ssd1306/          # OLED библиотека (добавлена)
├── main/
│   ├── main.c            # Основной код (OLED Hello World)
│   ├── CMakeLists.txt    # REQUIRES ssd1306
│   └── Kconfig.projbuild
├── PLAN.md               # План разработки метеостанции
├── CLAUDE.md             # Этот файл
└── ...
```

## Configuration (menuconfig)

Настройки OLED: `Component config -> SSD1306 Configuration`
- Interface: I2C (по умолчанию)
- Panel: 128x64 (по умолчанию)
- SDA GPIO: 21
- SCL GPIO: 22
- RESET GPIO: -1 (не используется)

## Adding New Components

1. Create directory in `components/` with component name
2. Add `CMakeLists.txt` with `idf_component_register()`
3. Add `REQUIRES component_name` in `main/CMakeLists.txt`
4. Run `make fullclean && make build`
