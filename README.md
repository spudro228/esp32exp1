# ESP32 Development Environment

Среда разработки на C для ESP32 с использованием ESP-IDF v5.2 и Docker. Первый проект — мигание встроенным светодиодом (Hello World для микроконтроллеров).

## Архитектура

```
Docker Container (espressif/idf:v5.2)     Native macOS
+----------------------------------+     +------------------+
|  ESP-IDF, CMake, Xtensa toolchain |---->|  esptool.py      |
|  idf.py build                     |.bin |  pyserial        |
+----------------------------------+     +--------+---------+
                                                  | USB
                                                  v
                                            ESP32 Board
```

Docker используется для компиляции (ESP-IDF toolchain), а прошивка выполняется через нативный esptool.py, так как Docker Desktop на macOS не пробрасывает USB-устройства в контейнер.

## Требования

### Обязательные компоненты

| Компонент | Описание | Установка |
|-----------|----------|-----------|
| Docker Desktop | Контейнеризация для сборки | [docker.com](https://www.docker.com/products/docker-desktop/) |
| Python 3 | Для esptool и pyserial | Предустановлен на macOS |
| esptool | Утилита прошивки ESP32 | `pip3 install --break-system-packages esptool` |
| pyserial | Serial-монитор | `pip3 install --break-system-packages pyserial` |

### USB-драйвер (один из)

В зависимости от чипа USB-UART на вашей плате:

```bash
# CH340 (частый на платах с AliExpress)
brew install --cask wch-ch34x-usb-serial-driver

# CP210x (Silicon Labs)
brew install --cask silicon-labs-vcp-driver
```

После установки драйвера может потребоваться перезагрузка.

## Quick Start

```bash
# 1. Клонировать проект
git clone <repository-url> && cd esp32hello

# 2. Собрать прошивку (первый раз скачает Docker-образ ~2GB)
make build

# 3. Найти USB-порт подключенной платы
ls /dev/cu.*
# Пример вывода: /dev/cu.usbserial-0001 или /dev/cu.wchusbserial140

# 4. Прошить плату (подставьте свой порт)
make flash PORT=/dev/cu.usbserial-0001

# 5. Открыть serial-монитор для просмотра логов (Ctrl+] для выхода)
make monitor PORT=/dev/cu.usbserial-0001
```

## Доступные команды

| Команда | Описание |
|---------|----------|
| `make build` | Собрать прошивку в Docker-контейнере |
| `make flash PORT=/dev/cu.XXX` | Прошить плату через USB |
| `make monitor PORT=/dev/cu.XXX` | Открыть serial-монитор (Ctrl+] для выхода) |
| `make flash-monitor PORT=/dev/cu.XXX` | Прошить и сразу открыть монитор |
| `make menuconfig` | Интерактивная конфигурация проекта |
| `make clean` | Очистить артефакты сборки |
| `make fullclean` | Полная очистка (включая sdkconfig) |
| `make shell` | Войти в Docker-контейнер |
| `make format` | Форматировать код (clang-format) |
| `make erase PORT=/dev/cu.XXX` | Стереть весь flash |
| `make size` | Показать размер прошивки |
| `make info` | Информация о проекте |
| `make help` | Показать справку по командам |

## Настройка проекта

### Через menuconfig

Запустите интерактивное меню конфигурации:

```bash
make menuconfig
```

Перейдите в раздел **Blink Configuration** для изменения параметров:

- **Blink GPIO number** — номер GPIO для светодиода (по умолчанию: 2)
- **Blink period in ms** — период мигания в миллисекундах (по умолчанию: 500)

### Через sdkconfig.defaults

Для постоянных настроек по умолчанию отредактируйте файл `sdkconfig.defaults`:

```ini
CONFIG_BLINK_GPIO=2
CONFIG_BLINK_PERIOD_MS=500
```

После изменения `sdkconfig.defaults` выполните:

```bash
make fullclean
make build
```

## Структура проекта

```
esp32hello/
├── docker/
│   └── Dockerfile              # Образ ESP-IDF для сборки
├── components/                 # Кастомные ESP-IDF компоненты
│   └── .gitkeep
├── main/
│   ├── CMakeLists.txt          # Регистрация компонента main
│   ├── main.c                  # Код приложения (app_main)
│   └── Kconfig.projbuild       # Настройки для menuconfig
├── CMakeLists.txt              # Корневой файл проекта ESP-IDF
├── sdkconfig.defaults          # Настройки Kconfig по умолчанию
├── partitions.csv              # Таблица разделов flash
├── docker-compose.yml          # Конфигурация Docker Compose
├── Makefile                    # Команды разработчика
├── .clang-format               # Стиль форматирования кода
├── .gitignore                  # Игнорируемые файлы Git
└── README.md                   # Этот файл
```

### Описание ключевых файлов

| Файл | Назначение |
|------|------------|
| `main/main.c` | Точка входа `app_main()`, логика мигания светодиодом |
| `main/Kconfig.projbuild` | Определение настроек для menuconfig |
| `sdkconfig.defaults` | Значения Kconfig по умолчанию |
| `partitions.csv` | Разметка flash-памяти (NVS, PHY, приложение) |
| `docker-compose.yml` | Сервис сборки с кэшированием |
| `Makefile` | Обертка над idf.py и esptool.py |

## Кнопки на плате

| Кнопка | Назначение |
|--------|------------|
| **RESET (EN)** | Перезагрузка микроконтроллера — программа запускается заново |
| **BOOT (GPIO0)** | Режим загрузчика — зажать при RESET для ручной прошивки |

### Ручной вход в режим прошивки

Если автоматическая прошивка не работает ("Failed to connect"):
1. Зажмите **BOOT**
2. Нажмите и отпустите **RESET**
3. Отпустите **BOOT**
4. Запустите `make flash`

## Troubleshooting

### "Port not found" / "No serial ports found"

**Причина:** USB-драйвер не установлен или плата не подключена.

**Решение:**
1. Проверьте подключение USB-кабеля
2. Установите соответствующий драйвер:
   ```bash
   # Для CH340
   brew install --cask wch-ch34x-usb-serial-driver

   # Для CP210x
   brew install --cask silicon-labs-vcp-driver
   ```
3. Перезагрузите компьютер
4. Проверьте порты: `ls /dev/cu.*`

### "Permission denied" при доступе к порту

**Причина:** Недостаточно прав для доступа к USB-устройству.

**Решение:**
```bash
# Проверьте группу устройства
ls -la /dev/cu.usbserial*

# На macOS обычно достаточно добавить пользователя в группу wheel
# или использовать sudo (не рекомендуется для постоянного использования)
```

### "Failed to connect" / "Timed out waiting for packet header"

**Причина:** ESP32 не входит в режим загрузки.

**Решение:**
1. Нажмите и удерживайте кнопку **BOOT** на плате
2. Нажмите и отпустите кнопку **EN** (Reset)
3. Отпустите кнопку **BOOT**
4. Запустите `make flash` в течение нескольких секунд

Некоторые платы делают это автоматически — попробуйте прошить без ручных действий.

### "Build failed" / Ошибки компиляции

**Причина:** Поврежденный кэш сборки или sdkconfig.

**Решение:**
```bash
# Полная очистка
make fullclean

# Пересборка
make build
```

### Docker-образ не скачивается / ошибки Docker

**Причина:** Проблемы с Docker Desktop или сетью.

**Решение:**
1. Убедитесь, что Docker Desktop запущен
2. Проверьте подключение к интернету
3. Попробуйте вручную скачать образ:
   ```bash
   docker pull espressif/idf:v5.2
   ```

### Светодиод не мигает после прошивки

**Причина:** Неправильный GPIO или светодиод подключен иначе.

**Решение:**
1. Узнайте GPIO встроенного светодиода вашей платы (обычно 2, 5 или 8)
2. Измените настройку через menuconfig:
   ```bash
   make menuconfig
   # Blink Configuration -> Blink GPIO number
   ```
3. Пересоберите и прошейте:
   ```bash
   make build
   make flash PORT=/dev/cu.XXX
   ```

## Полезные ссылки

- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/v5.2/esp32/index.html)
- [ESP32 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf)
- [FreeRTOS API Reference](https://www.freertos.org/a00106.html)
- [ESP-IDF GitHub Repository](https://github.com/espressif/esp-idf)
- [esptool.py Documentation](https://docs.espressif.com/projects/esptool/en/latest/)
