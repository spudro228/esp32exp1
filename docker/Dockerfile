FROM espressif/idf:v5.2

# Дополнительные инструменты для разработки
RUN apt-get update && apt-get install -y \
    clang-format \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /project

# Не используем ENTRYPOINT, команды через docker-compose
