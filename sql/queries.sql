-- 10 различных SQL-запросов к БД «Служба курьерской доставки» (PostgreSQL)

-- Запрос 1: Активные курьеры с рейтингом выше 4.7 (WHERE, ORDER BY)
SELECT courier_id, full_name, transport, rating
FROM couriers
WHERE is_active = TRUE AND rating > 4.70
ORDER BY rating DESC;

-- Запрос 2: Подробная информация по доставленным заказам (INNER JOIN по 4 таблицам, WHERE)
SELECT o.order_id, c.full_name AS client, cr.full_name AS courier,
       t.name AS tariff, o.created_at, o.delivery_address
FROM orders o
INNER JOIN clients  c  ON o.client_id  = c.client_id
INNER JOIN couriers cr ON o.courier_id = cr.courier_id
INNER JOIN tariffs  t  ON o.tariff_id  = t.tariff_id
WHERE o.status = 'delivered'
ORDER BY o.created_at;

-- Запрос 3: Клиенты, не оформившие ни одного заказа (LEFT JOIN, WHERE IS NULL)
SELECT c.client_id, c.full_name, c.city, c.email
FROM clients c
LEFT JOIN orders o ON c.client_id = o.client_id
WHERE o.order_id IS NULL;

-- Запрос 4: Количество заказов по каждому тарифу, включая неиспользуемые (RIGHT JOIN, GROUP BY, COUNT)
SELECT t.name AS tariff, t.base_price, COUNT(o.order_id) AS orders_count
FROM orders o
RIGHT JOIN tariffs t ON o.tariff_id = t.tariff_id
GROUP BY t.tariff_id, t.name, t.base_price
ORDER BY orders_count DESC, t.name;

-- Запрос 5: Сводка по заказам — число посылок, общий вес и объявленная стоимость (INNER JOIN, GROUP BY, COUNT, SUM)
SELECT o.order_id, o.status,
       COUNT(i.item_id) AS items_count,
       SUM(i.weight_kg) AS total_weight_kg,
       SUM(i.declared_value) AS total_value
FROM orders o
INNER JOIN order_items i ON o.order_id = i.order_id
GROUP BY o.order_id, o.status
ORDER BY total_value DESC;

-- Запрос 6: Курьеры с более чем 1 заказом и средним весом посылки (JOIN, GROUP BY, HAVING, COUNT, AVG)
SELECT cr.full_name AS courier, cr.transport,
       COUNT(DISTINCT o.order_id) AS orders_count,
       ROUND(AVG(i.weight_kg), 2) AS avg_item_weight
FROM couriers cr
INNER JOIN orders o      ON cr.courier_id = o.courier_id
INNER JOIN order_items i ON o.order_id    = i.order_id
GROUP BY cr.courier_id, cr.full_name, cr.transport
HAVING COUNT(DISTINCT o.order_id) > 1
ORDER BY orders_count DESC;

-- Запрос 7: Выручка службы доставки по тарифам среди доставленных заказов (подзапрос + JOIN + SUM)
SELECT t.name AS tariff,
       COUNT(ow.order_id) AS delivered_orders,
       ROUND(SUM(t.base_price + ow.order_weight * t.price_per_kg), 2) AS total_revenue
FROM tariffs t
INNER JOIN (
    SELECT o.order_id, o.tariff_id, SUM(i.weight_kg) AS order_weight
    FROM orders o
    INNER JOIN order_items i ON o.order_id = i.order_id
    WHERE o.status = 'delivered'
    GROUP BY o.order_id, o.tariff_id
) ow ON t.tariff_id = ow.tariff_id
GROUP BY t.tariff_id, t.name
ORDER BY total_revenue DESC;

-- Запрос 8: Посылки тяжелее среднего веса всех посылок (подзапрос в WHERE, AVG)
SELECT i.item_id, i.order_id, i.title, i.weight_kg, i.declared_value
FROM order_items i
WHERE i.weight_kg > (SELECT AVG(weight_kg) FROM order_items)
ORDER BY i.weight_kg DESC;

-- Запрос 9: Города с суммарной объявленной стоимостью отправлений выше 10 000 руб. (JOIN, GROUP BY, HAVING, SUM)
SELECT c.city,
       COUNT(DISTINCT o.order_id) AS orders_count,
       SUM(i.declared_value) AS total_declared_value
FROM clients c
INNER JOIN orders o      ON c.client_id = o.client_id
INNER JOIN order_items i ON o.order_id  = i.order_id
GROUP BY c.city
HAVING SUM(i.declared_value) > 10000
ORDER BY total_declared_value DESC;

-- Запрос 10: Самый тяжёлый заказ с полной детализацией (CTE WITH, JOIN, агрегаты, MAX/LIMIT)
WITH order_weights AS (
    SELECT o.order_id, o.client_id, o.courier_id, o.tariff_id, o.status,
           COUNT(i.item_id) AS items_count,
           SUM(i.weight_kg) AS total_weight
    FROM orders o
    INNER JOIN order_items i ON o.order_id = i.order_id
    GROUP BY o.order_id, o.client_id, o.courier_id, o.tariff_id, o.status
)
SELECT ow.order_id, c.full_name AS client, cr.full_name AS courier,
       t.name AS tariff, ow.items_count, ow.total_weight
FROM order_weights ow
INNER JOIN clients  c  ON ow.client_id  = c.client_id
INNER JOIN couriers cr ON ow.courier_id = cr.courier_id
INNER JOIN tariffs  t  ON ow.tariff_id  = t.tariff_id
WHERE ow.total_weight = (SELECT MAX(total_weight) FROM order_weights);
