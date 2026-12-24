#!/usr/bin/env bash
set -e

DB_NAME="delivery_db"

echo "1) Создаём роль PostgreSQL для пользователя $USER (если ещё не создана)..."
sudo -u postgres createuser -s "$USER" 2>/dev/null || true

echo "2) Пересоздаём базу данных $DB_NAME..."
sudo -u postgres dropdb --if-exists "$DB_NAME"
sudo -u postgres createdb -O "$USER" "$DB_NAME"

echo "3) Загружаем схему (sql/schema.sql) и тестовые данные (sql/seed.sql)..."
psql -d "$DB_NAME" -v ON_ERROR_STOP=1 -f sql/schema.sql
psql -d "$DB_NAME" -v ON_ERROR_STOP=1 -f sql/seed.sql

echo "Готово! Проверка списка таблиц:"
psql -d "$DB_NAME" -c "\dt"
