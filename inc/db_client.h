#ifndef DB_CLIENT_H
#define DB_CLIENT_H

#include <libpq-fe.h>
#include <string>
#include <vector>

using namespace std;

struct QueryItem {
    int id;
    string title;
    string sql;
};

// Класс-обёртка над подключением PostgreSQL (libpq)
class DeliveryDB {
private:
    PGconn* conn_;

    static size_t utf8Width(const string& s);
    static string padUtf8(const string& s, size_t width);

public:
    DeliveryDB();
    DeliveryDB(const DeliveryDB&) = delete;
    DeliveryDB& operator=(const DeliveryDB&) = delete;
    ~DeliveryDB();

    bool connect(const string& connInfo);
    void disconnect();
    bool isConnected() const;

    bool executeSelect(const string& sql) const;
    void printResultTable(PGresult* res) const;

    // Параметризованные операции CRUD (защита от SQL-инъекций через PQexecParams)
    int addClient(const string& fullName, const string& phone,
                  const string& email, const string& city) const;
    bool updateOrderStatus(int orderId, const string& newStatus) const;
    bool deleteClientById(int clientId) const;
};

vector<QueryItem> getPresetQueries();

#endif
