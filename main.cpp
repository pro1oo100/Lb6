#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "inc/db_client.h"

using namespace std;

static void runOneQuery(const DeliveryDB& db, const QueryItem& q) {
    cout << "\n=== Запрос " << q.id << ": " << q.title << " ===\n";
    db.executeSelect(q.sql);
}

static void runCrudDemo(const DeliveryDB& db) {
    cout << "\n=== Демонстрация параметризованных операций INSERT / UPDATE / DELETE ===\n";

    int newId = db.addClient("Тестов Кирилл Олегович", "+7-999-000-11-22",
                             "testov@mail.ru", "Бердск");
    if (newId > 0) {
        cout << "1) INSERT: добавлен клиент с client_id = " << newId << "\n";
        db.executeSelect("SELECT client_id, full_name, city FROM clients WHERE client_id = " +
                         to_string(newId) + ";");
    }

    if (db.updateOrderStatus(6, "in_transit")) {
        cout << "2) UPDATE: статус заказа #6 изменён на 'in_transit'\n";
        db.executeSelect("SELECT order_id, status, delivery_address FROM orders WHERE order_id = 6;");
        db.updateOrderStatus(6, "created"); // возвращаем исходное состояние
        cout << "   (статус заказа #6 возвращён в 'created')\n";
    }

    if (newId > 0 && db.deleteClientById(newId)) {
        cout << "3) DELETE: тестовый клиент с client_id = " << newId << " удалён.\n";
    }
}

static void runInteractiveMenu(const DeliveryDB& db, const vector<QueryItem>& queries) {
    while (true) {
        cout << "\n=== БД «Служба курьерской доставки» (PostgreSQL + C++) ===\n";
        for (const auto& q : queries) {
            cout << " " << q.id << " - " << q.title << "\n";
        }
        cout << " 11 - Выполнить все 10 запросов подряд\n"
             << " 12 - Демонстрация INSERT / UPDATE / DELETE\n"
             << "  0 - Выход\n> ";

        int choice = -1;
        if (!(cin >> choice) || choice == 0) {
            break;
        }
        if (choice >= 1 && choice <= static_cast<int>(queries.size())) {
            runOneQuery(db, queries[choice - 1]);
        } else if (choice == 11) {
            for (const auto& q : queries) {
                runOneQuery(db, q);
            }
        } else if (choice == 12) {
            runCrudDemo(db);
        } else {
            cout << "Неизвестный пункт меню.\n";
        }
    }
}

int main(int argc, char* argv[]) {
    const char* envConn = getenv("DATABASE_URL");
    string connInfo = (envConn != nullptr) ? string(envConn) : "dbname=delivery_db";

    string mode = "menu";
    int singleQuery = 0;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--conn" && i + 1 < argc) {
            connInfo = argv[++i];
        } else if (arg == "--all") {
            mode = "all";
        } else if (arg == "--crud") {
            mode = "crud";
        } else if (arg == "--range" && i + 2 < argc) {
            mode = "range";
            singleQuery = atoi(argv[++i]);
            // store upper bound in env or parse below
            i++;
        } else if (arg == "--query" && i + 1 < argc) {
            mode = "single";
            singleQuery = atoi(argv[++i]);
        }
    }

    int rangeFrom = 1, rangeTo = 10;
    if (mode == "range") {
        for (int i = 1; i + 2 < argc; i++) {
            if (string(argv[i]) == "--range") {
                rangeFrom = atoi(argv[i + 1]);
                rangeTo = atoi(argv[i + 2]);
            }
        }
    }

    DeliveryDB db;
    if (!db.connect(connInfo)) {
        return 1;
    }

    vector<QueryItem> queries = getPresetQueries();

    if (mode == "all") {
        for (const auto& q : queries) {
            runOneQuery(db, q);
        }
    } else if (mode == "range") {
        for (const auto& q : queries) {
            if (q.id >= rangeFrom && q.id <= rangeTo) {
                runOneQuery(db, q);
            }
        }
    } else if (mode == "single") {
        if (singleQuery < 1 || singleQuery > static_cast<int>(queries.size())) {
            cerr << "Номер запроса должен быть от 1 до " << queries.size() << endl;
            return 1;
        }
        runOneQuery(db, queries[singleQuery - 1]);
    } else if (mode == "crud") {
        runCrudDemo(db);
    } else {
        runInteractiveMenu(db, queries);
    }

    return 0;
}
