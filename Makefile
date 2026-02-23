# =============================================================================
# ESP32 Development Makefile
# Сборка в Docker, прошивка через esptool на хосте
# =============================================================================

# === Настройки ===
# USB порт (найти: ls /dev/cu.*)
PORT ?= /dev/cu.usbserial-0001
# Скорость прошивки
BAUD ?= 460800
# Скорость монитора
MONITOR_BAUD ?= 115200
# Имя проекта (должно совпадать с CMakeLists.txt)
PROJECT_NAME = esp32-dev
# Директория сборки
BUILD_DIR = build
# Путь к бинарникам
BOOTLOADER = $(BUILD_DIR)/bootloader/bootloader.bin
PARTITION_TABLE = $(BUILD_DIR)/partition_table/partition-table.bin
FIRMWARE = $(BUILD_DIR)/$(PROJECT_NAME).bin

# === Docker ===
DOCKER_COMPOSE = docker compose
DOCKER_RUN = $(DOCKER_COMPOSE) run --rm
DOCKER_EXEC = $(DOCKER_RUN) idf bash -c "source /opt/esp/idf/export.sh &&

# === Цвета для вывода ===
GREEN  = \033[0;32m
YELLOW = \033[0;33m
RED    = \033[0;31m
BLUE   = \033[0;34m
NC     = \033[0m # No Color

# === Цели ===
.PHONY: all build flash monitor flash-monitor clean fullclean \
        menuconfig shell format check-port help docker-build \
        erase info size

# -----------------------------------------------------------------------------
# Основные команды
# -----------------------------------------------------------------------------

all: build ## Сборка по умолчанию

build: docker-build ## 🔨 Собрать прошивку в Docker
	@echo "$(GREEN)🔨 Building firmware...$(NC)"
	@$(DOCKER_EXEC) idf.py build"
	@echo "$(GREEN)✅ Build complete!$(NC)"
	@echo "   Firmware: $(FIRMWARE)"
	@$(MAKE) size --no-print-directory

flash: check-port ## 📤 Прошить плату
	@echo "$(YELLOW)📤 Flashing to $(PORT)...$(NC)"
	@python3 -m esptool --chip esp32 --port $(PORT) --baud $(BAUD) \
		--before default-reset --after hard-reset \
		write-flash --flash-mode dio --flash-size 4MB --flash-freq 40m \
		0x1000 $(BOOTLOADER) \
		0x8000 $(PARTITION_TABLE) \
		0x10000 $(FIRMWARE)
	@echo "$(GREEN)✅ Flash complete!$(NC)"

monitor: check-port ## 🔍 Открыть serial monitor (Ctrl+] для выхода)
	@echo "$(BLUE)🔍 Starting monitor on $(PORT) at $(MONITOR_BAUD) baud...$(NC)"
	@echo "   Press Ctrl+] to exit"
	@python3 -m serial.tools.miniterm --raw $(PORT) $(MONITOR_BAUD)

flash-monitor: flash monitor ## 📤🔍 Прошить и открыть monitor

# -----------------------------------------------------------------------------
# Конфигурация
# -----------------------------------------------------------------------------

menuconfig: docker-build ## ⚙️  Открыть конфигурацию (интерактивно)
	@echo "$(BLUE)⚙️  Opening menuconfig...$(NC)"
	@$(DOCKER_COMPOSE) run --rm -it idf bash -c \
		"source /opt/esp/idf/export.sh && idf.py menuconfig"

# -----------------------------------------------------------------------------
# Очистка
# -----------------------------------------------------------------------------

clean: ## 🧹 Очистить артефакты сборки
	@echo "$(YELLOW)🧹 Cleaning build artifacts...$(NC)"
	@$(DOCKER_EXEC) idf.py clean"
	@echo "$(GREEN)✅ Clean complete!$(NC)"

fullclean: ## 🧹 Полная очистка (включая sdkconfig)
	@echo "$(YELLOW)🧹 Full clean...$(NC)"
	@$(DOCKER_EXEC) idf.py fullclean"
	@rm -f sdkconfig sdkconfig.old
	@echo "$(GREEN)✅ Full clean complete!$(NC)"

# -----------------------------------------------------------------------------
# Утилиты
# -----------------------------------------------------------------------------

shell: docker-build ## 🐚 Войти в Docker контейнер
	@echo "$(BLUE)🐚 Entering Docker shell...$(NC)"
	@$(DOCKER_COMPOSE) run --rm -it idf bash -c \
		"source /opt/esp/idf/export.sh && exec bash"

format: ## 🎨 Форматировать код
	@echo "$(BLUE)🎨 Formatting code...$(NC)"
	@$(DOCKER_EXEC) find main components -name '*.c' -o -name '*.h' | xargs clang-format -i"
	@echo "$(GREEN)✅ Format complete!$(NC)"

erase: check-port ## 💥 Стереть flash полностью
	@echo "$(RED)💥 Erasing flash on $(PORT)...$(NC)"
	@python3 -m esptool --chip esp32 --port $(PORT) erase-flash
	@echo "$(GREEN)✅ Erase complete!$(NC)"

size: ## 📊 Показать размер прошивки
	@echo "$(BLUE)📊 Firmware size:$(NC)"
	@$(DOCKER_EXEC) idf.py size"

info: ## ℹ️  Информация о проекте
	@echo "$(BLUE)ℹ️  Project Information$(NC)"
	@echo "   Project:  $(PROJECT_NAME)"
	@echo "   Port:     $(PORT)"
	@echo "   Baud:     $(BAUD)"
	@echo "   ESP-IDF:  v5.2"
	@echo ""
	@echo "$(BLUE)📁 Build artifacts:$(NC)"
	@[ -f $(FIRMWARE) ] && echo "   $(GREEN)✓$(NC) $(FIRMWARE)" || echo "   $(RED)✗$(NC) $(FIRMWARE) (not built)"
	@[ -f $(BOOTLOADER) ] && echo "   $(GREEN)✓$(NC) $(BOOTLOADER)" || echo "   $(RED)✗$(NC) $(BOOTLOADER) (not built)"

# -----------------------------------------------------------------------------
# Проверки
# -----------------------------------------------------------------------------

check-port:
	@if [ ! -e $(PORT) ]; then \
		echo "$(RED)❌ Error: Port $(PORT) not found$(NC)"; \
		echo ""; \
		echo "Available ports:"; \
		ls /dev/cu.* 2>/dev/null || echo "   No serial ports found"; \
		echo ""; \
		echo "Usage: make flash PORT=/dev/cu.YOUR_PORT"; \
		echo ""; \
		echo "💡 Tip: If no ports found, install USB driver:"; \
		echo "   CH340:  brew install --cask wch-ch34x-usb-serial-driver"; \
		echo "   CP210x: brew install --cask silicon-labs-vcp-driver"; \
		exit 1; \
	fi

docker-build:
	@$(DOCKER_COMPOSE) build --quiet

# -----------------------------------------------------------------------------
# Справка
# -----------------------------------------------------------------------------

help: ## 📖 Показать эту справку
	@echo ""
	@echo "$(BLUE)ESP32 Development Commands$(NC)"
	@echo "$(BLUE)==========================$(NC)"
	@echo ""
	@grep -E '^[a-zA-Z_-]+:.*?## .*$$' $(MAKEFILE_LIST) | sort | \
		awk 'BEGIN {FS = ":.*?## "}; {printf "  $(GREEN)%-15s$(NC) %s\n", $$1, $$2}'
	@echo ""
	@echo "$(BLUE)Examples:$(NC)"
	@echo "  make build                    # Build firmware"
	@echo "  make flash PORT=/dev/cu.XXX   # Flash to specific port"
	@echo "  make flash-monitor            # Flash and open monitor"
	@echo "  make menuconfig               # Configure project"
	@echo ""
