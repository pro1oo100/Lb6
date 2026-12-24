#include <algorithm>
#include <iostream>
#include "../inc/db_client.h"

DeliveryDB::DeliveryDB() : conn_(nullptr) {}

DeliveryDB::~DeliveryDB() {
    disconnect();
}

bool DeliveryDB::connect(const string& connInfo) {
    disconnect();
    conn_ = PQconnectdb(connInfo.c_str());
    if (PQstatus(conn_) != CONNECTION_OK) {
        cerr << "Ошибка подключения к PostgreSQL: " << PQerrorMessage(conn_) << endl;
        disconnect();
        return false;
    }
    return true;
}

void DeliveryDB::disconnect() {
    if (conn_ != nullptr) {
        PQfinish(conn_);
        conn_ = nullptr;
    }
}

bool DeliveryDB::isConnected() const {
    return conn_ != nullptr && PQstatus(conn_) == CONNECTION_OK;
}

size_t DeliveryDB::utf8Width(const string& s) {
    size_t w = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            w++;
        }
    }
    return w;
}

string DeliveryDB::padUtf8(const string& s, size_t width) {
    size_t w = utf8Width(s);
    if (w >= width) {
        return s;
    }
    return s + string(width - w, ' ');
}

void DeliveryDB::printResultTable(PGresult* res) const {
    int rows = PQntuples(res);
    int cols = PQnfields(res);

    vector<size_t> widths(cols, 0);
    for (int c = 0; c < cols; c++) {
        widths[c] = utf8Width(PQfname(res, c));
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            string val = PQgetisnull(res, r, c) ? "NULL" : PQgetvalue(res, r, c);
            widths[c] = max(widths[c], utf8Width(val));
        }
    }

    auto printSep = [&]() {
        cout << "+";
        for (int c = 0; c < cols; c++) {
            cout << string(widths[c] + 2, '-') << "+";
        }
        cout << "\n";
    };

    printSep();
    cout << "|";
    for (int c = 0; c < cols; c++) {
        cout << " " << padUtf8(PQfname(res, c), widths[c]) << " |";
    }
    cout << "\n";
    printSep();

    for (int r = 0; r < rows; r++) {
        cout << "|";
        for (int c = 0; c < cols; c++) {
            string val = PQgetisnull(res, r, c) ? "NULL" : PQgetvalue(res, r, c);
            cout << " " << padUtf8(val, widths[c]) << " |";
        }
        cout << "\n";
    }
    printSep();
    cout << "Строк: " << rows << "\n";
}

bool DeliveryDB::executeSelect(const string& sql) const {
    if (!isConnected()) {
        cerr << "Нет активного подключения к БД." << endl;
        return false;
    }
    PGresult* res = PQexec(conn_, sql.c_str());
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Ошибка SQL-запроса: " << PQerrorMessage(conn_) << endl;
        PQclear(res);
        return false;
    }
    printResultTable(res);
    PQclear(res);
    return true;
}

int DeliveryDB::addClient(const string& fullName, const string& phone,
                          const string& email, const string& city) const {
    const char* sql =
        "INSERT INTO clients (full_name, phone, email, city) "
        "VALUES ($1, $2, $3, $4) RETURNING client_id;";
    const char* params[4] = {
        fullName.c_str(), phone.c_str(), email.c_str(), city.c_str()
    };

    PGresult* res = PQexecParams(conn_, sql, 4, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Ошибка добавления клиента: " << PQerrorMessage(conn_) << endl;
        PQclear(res);
        return -1;
    }
    int newId = stoi(PQgetvalue(res, 0, 0));
    PQclear(res);
    return newId;
}

bool DeliveryDB::updateOrderStatus(int orderId, const string& newStatus) const {
    const char* sql = "UPDATE orders SET status = $1 WHERE order_id = $2;";
    string idStr = to_string(orderId);
    const char* params[2] = {newStatus.c_str(), idStr.c_str()};

    PGresult* res = PQexecParams(conn_, sql, 2, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Ошибка обновления статуса: " << PQerrorMessage(conn_) << endl;
        PQclear(res);
        return false;
    }
    string affected = PQcmdTuples(res);
    PQclear(res);
    return affected != "0";
}

bool DeliveryDB::deleteClientById(int clientId) const {
    const char* sql = "DELETE FROM clients WHERE client_id = $1;";
    string idStr = to_string(clientId);
    const char* params[1] = {idStr.c_str()};

    PGresult* res = PQexecParams(conn_, sql, 1, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Ошибка удаления клиента: " << PQerrorMessage(conn_) << endl;
        PQclear(res);
        return false;
    }
    string affected = PQcmdTuples(res);
    PQclear(res);
    return affected != "0";
}

vector<QueryItem> getPresetQueries() {
    return {
        {
            1,
            "Активные курьеры с рейтингом выше 4.7 (WHERE, ORDER BY)",
            "SELECT courier_id, full_name, transport, rating "
            "FROM couriers "
            "WHERE is_active = TRUE AND rating > 4.70 "
            "ORDER BY rating DESC;"
        },
        {
            2,
            "Доставленные заказы: клиент, курьер, тариф и адрес (INNER JOIN x3, WHERE)",
            "SELECT o.order_id, c.full_name AS client, cr.full_name AS courier, "
            "       t.name AS tariff, o.created_at, o.delivery_address "
            "FROM orders o "
            "INNER JOIN clients  c  ON o.client_id  = c.client_id "
            "INNER JOIN couriers cr ON o.courier_id = cr.courier_id "
            "INNER JOIN tariffs  t  ON o.tariff_id  = t.tariff_id "
            "WHERE o.status = 'delivered' "
            "ORDER BY o.created_at;"
        },
        {
            3,
            "Клиенты без единого заказа (LEFT JOIN, WHERE IS NULL)",
            "SELECT c.client_id, c.full_name, c.city, c.email "
            "FROM clients c "
            "LEFT JOIN orders o ON c.client_id = o.client_id "
            "WHERE o.order_id IS NULL;"
        },
        {
            4,
            "Число заказов по каждому тарифу, включая пустые (RIGHT JOIN, GROUP BY, COUNT)",
            "SELECT t.name AS tariff, t.base_price, COUNT(o.order_id) AS orders_count "
            "FROM orders o "
            "RIGHT JOIN tariffs t ON o.tariff_id = t.tariff_id "
            "GROUP BY t.tariff_id, t.name, t.base_price "
            "ORDER BY orders_count DESC, t.name;"
        },
        {
            5,
            "Посылки, общий вес и объявленная стоимость по заказам (INNER JOIN, GROUP BY, COUNT, SUM)",
            "SELECT o.order_id, o.status, "
            "       COUNT(i.item_id) AS items_count, "
            "       SUM(i.weight_kg) AS total_weight_kg, "
            "       SUM(i.declared_value) AS total_value "
            "FROM orders o "
            "INNER JOIN order_items i ON o.order_id = i.order_id "
            "GROUP BY o.order_id, o.status "
            "ORDER BY total_value DESC;"
        },
        {
            6,
            "Курьеры с более чем 1 заказом и средним весом посылки (JOIN, GROUP BY, HAVING, AVG)",
            "SELECT cr.full_name AS courier, cr.transport, "
            "       COUNT(DISTINCT o.order_id) AS orders_count, "
            "       ROUND(AVG(i.weight_kg), 2) AS avg_item_weight "
            "FROM couriers cr "
            "INNER JOIN orders o      ON cr.courier_id = o.courier_id "
            "INNER JOIN order_items i ON o.order_id    = i.order_id "
            "GROUP BY cr.courier_id, cr.full_name, cr.transport "
            "HAVING COUNT(DISTINCT o.order_id) > 1 "
            "ORDER BY orders_count DESC;"
        },
        {
            7,
            "Выручка службы доставки по тарифам для доставленных заказов (подзапрос, JOIN, SUM)",
            "SELECT t.name AS tariff, "
            "       COUNT(ow.order_id) AS delivered_orders, "
            "       ROUND(SUM(t.base_price + ow.order_weight * t.price_per_kg), 2) AS total_revenue "
            "FROM tariffs t "
            "INNER JOIN ( "
            "    SELECT o.order_id, o.tariff_id, SUM(i.weight_kg) AS order_weight "
            "    FROM orders o "
            "    INNER JOIN order_items i ON o.order_id = i.order_id "
            "    WHERE o.status = 'delivered' "
            "    GROUP BY o.order_id, o.tariff_id "
            ") ow ON t.tariff_id = ow.tariff_id "
            "GROUP BY t.tariff_id, t.name "
            "ORDER BY total_revenue DESC;"
        },
        {
            8,
            "Посылки тяжелее среднего веса по всей базе (подзапрос в WHERE, AVG)",
            "SELECT i.item_id, i.order_id, i.title, i.weight_kg, i.declared_value "
            "FROM order_items i "
            "WHERE i.weight_kg > (SELECT AVG(weight_kg) FROM order_items) "
            "ORDER BY i.weight_kg DESC;"
        },
        {
            9,
            "Города с суммарной объявленной стоимостью выше 10 000 руб. (JOIN, GROUP BY, HAVING, SUM)",
            "SELECT c.city, "
            "       COUNT(DISTINCT o.order_id) AS orders_count, "
            "       SUM(i.declared_value) AS total_declared_value "
            "FROM clients c "
            "INNER JOIN orders o      ON c.client_id = o.client_id "
            "INNER JOIN order_items i ON o.order_id  = i.order_id "
            "GROUP BY c.city "
            "HAVING SUM(i.declared_value) > 10000 "
            "ORDER BY total_declared_value DESC;"
        },
        {
            10,
            "Самый тяжёлый заказ с полной детализацией (CTE WITH, JOIN, MAX)",
            "WITH order_weights AS ( "
            "    SELECT o.order_id, o.client_id, o.courier_id, o.tariff_id, o.status, "
            "           COUNT(i.item_id) AS items_count, "
            "           SUM(i.weight_kg) AS total_weight "
            "    FROM orders o "
            "    INNER JOIN order_items i ON o.order_id = i.order_id "
            "    GROUP BY o.order_id, o.client_id, o.courier_id, o.tariff_id, o.status "
            ") "
            "SELECT ow.order_id, c.full_name AS client, cr.full_name AS courier, "
            "       t.name AS tariff, ow.items_count, ow.total_weight "
            "FROM order_weights ow "
            "INNER JOIN clients  c  ON ow.client_id  = c.client_id "
            "INNER JOIN couriers cr ON ow.courier_id = cr.courier_id "
            "INNER JOIN tariffs  t  ON ow.tariff_id  = t.tariff_id "
            "WHERE ow.total_weight = (SELECT MAX(total_weight) FROM order_weights);"
        }
    };
}
