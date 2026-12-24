-- Схема БД «Служба курьерской доставки» (PostgreSQL)
-- 5 связанных таблиц в третьей нормальной форме (3НФ)

DROP TABLE IF EXISTS order_items;
DROP TABLE IF EXISTS orders;
DROP TABLE IF EXISTS tariffs;
DROP TABLE IF EXISTS couriers;
DROP TABLE IF EXISTS clients;

-- 1. Клиенты
CREATE TABLE clients (
    client_id   SERIAL PRIMARY KEY,
    full_name   VARCHAR(100) NOT NULL,
    phone       VARCHAR(25)  NOT NULL UNIQUE,
    email       VARCHAR(100) NOT NULL UNIQUE,
    city        VARCHAR(60)  NOT NULL
);

-- 2. Курьеры
CREATE TABLE couriers (
    courier_id  SERIAL PRIMARY KEY,
    full_name   VARCHAR(100) NOT NULL,
    transport   VARCHAR(40)  NOT NULL CHECK (transport IN ('Пеший', 'Велосипед', 'Автомобиль', 'Мопед')),
    rating      NUMERIC(3,2) NOT NULL DEFAULT 5.00 CHECK (rating >= 1.00 AND rating <= 5.00),
    is_active   BOOLEAN      NOT NULL DEFAULT TRUE
);

-- 3. Тарифы доставки
CREATE TABLE tariffs (
    tariff_id     SERIAL PRIMARY KEY,
    name          VARCHAR(60)  NOT NULL UNIQUE,
    base_price    NUMERIC(10,2) NOT NULL CHECK (base_price >= 0),
    price_per_kg  NUMERIC(10,2) NOT NULL CHECK (price_per_kg >= 0),
    max_weight_kg NUMERIC(6,2)  NOT NULL CHECK (max_weight_kg > 0)
);

-- 4. Заказы (связывает clients, couriers и tariffs)
CREATE TABLE orders (
    order_id         SERIAL PRIMARY KEY,
    client_id        INT          NOT NULL REFERENCES clients(client_id) ON DELETE RESTRICT,
    courier_id       INT          REFERENCES couriers(courier_id) ON DELETE SET NULL,
    tariff_id        INT          NOT NULL REFERENCES tariffs(tariff_id) ON DELETE RESTRICT,
    created_at       DATE         NOT NULL DEFAULT CURRENT_DATE,
    status           VARCHAR(20)  NOT NULL CHECK (status IN ('created', 'in_transit', 'delivered', 'cancelled')),
    delivery_address VARCHAR(150) NOT NULL
);

-- 5. Посылки (позиции внутри заказа, связана с orders)
CREATE TABLE order_items (
    item_id        SERIAL PRIMARY KEY,
    order_id       INT           NOT NULL REFERENCES orders(order_id) ON DELETE CASCADE,
    title          VARCHAR(100)  NOT NULL,
    weight_kg      NUMERIC(6,2)  NOT NULL CHECK (weight_kg > 0),
    declared_value NUMERIC(10,2) NOT NULL CHECK (declared_value >= 0)
);
