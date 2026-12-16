#include "phonebook/PostgresStorage.h"
#include <libpq-fe.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace phonebook {

namespace {

std::string phoneTypeToDb(PhoneType type) {
    switch (type) {
        case PhoneType::Work:
            return "Work";
        case PhoneType::Home:
            return "Home";
        case PhoneType::Office:
            return "Office";
    }
    return "Work";
}

PhoneType phoneTypeFromDb(const std::string& raw) {
    if (raw == "Home") {
        return PhoneType::Home;
    }
    if (raw == "Office") {
        return PhoneType::Office;
    }
    return PhoneType::Work;
}

int parseIntOrZero(const char* raw) {
    if (raw == nullptr || *raw == '\0') {
        return 0;
    }
    return std::atoi(raw);
}

bool execSimple(PGconn* conn, const char* sql, std::string& outErr) {
    PGresult* res = PQexec(conn, sql);
    if (res == nullptr) {
        outErr = PQerrorMessage(conn);
        return false;
    }
    const ExecStatusType st = PQresultStatus(res);
    const bool ok = (st == PGRES_COMMAND_OK || st == PGRES_TUPLES_OK);
    if (!ok) {
        outErr = PQresultErrorMessage(res);
    }
    PQclear(res);
    return ok;
}

} // namespace

PostgresStorage::PostgresStorage(const DbConfig& config)
    : config_(config) {}

PostgresStorage::~PostgresStorage() {
    close();
}

bool PostgresStorage::open() {
    close();
    const std::string connInfo = AppConfig::buildConnInfo(config_);
    conn_ = PQconnectdb(connInfo.c_str());
    if (conn_ == nullptr) {
        lastError_ = "Не удалось выделить контекст подключения libpq.";
        return false;
    }
    if (PQstatus(conn_) != CONNECTION_OK) {
        lastError_ = PQerrorMessage(conn_);
        close();
        return false;
    }
    PQsetClientEncoding(conn_, "UTF8");
    if (!ensureSchema()) {
        close();
        return false;
    }
    lastError_.clear();
    return true;
}

void PostgresStorage::close() {
    if (conn_ != nullptr) {
        PQfinish(conn_);
        conn_ = nullptr;
    }
}

bool PostgresStorage::ensureSchema() {
    const char* ddl =
        "CREATE TABLE IF NOT EXISTS contacts ("
        "  id SERIAL PRIMARY KEY,"
        "  last_name TEXT NOT NULL,"
        "  first_name TEXT NOT NULL,"
        "  middle_name TEXT NOT NULL DEFAULT '',"
        "  address TEXT NOT NULL DEFAULT '',"
        "  birth_year INT NOT NULL,"
        "  birth_month INT NOT NULL,"
        "  birth_day INT NOT NULL,"
        "  email TEXT NOT NULL"
        ");"
        "CREATE TABLE IF NOT EXISTS contact_phones ("
        "  id SERIAL PRIMARY KEY,"
        "  contact_id INT NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
        "  phone_type TEXT NOT NULL,"
        "  phone_value TEXT NOT NULL"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_contact_phones_contact_id "
        "ON contact_phones(contact_id);";
    return execSimple(conn_, ddl, lastError_);
}

bool PostgresStorage::replacePhones(Id contactId, const std::vector<PhoneNumber>& phones) {
    const std::string idStr = std::to_string(contactId);
    const char* delSql = "DELETE FROM contact_phones WHERE contact_id = $1::int";
    const char* delParams[1] = {idStr.c_str()};
    PGresult* delRes = PQexecParams(conn_, delSql, 1, nullptr, delParams, nullptr, nullptr, 0);
    if (delRes == nullptr || PQresultStatus(delRes) != PGRES_COMMAND_OK) {
        lastError_ = delRes ? PQresultErrorMessage(delRes) : PQerrorMessage(conn_);
        if (delRes) {
            PQclear(delRes);
        }
        return false;
    }
    PQclear(delRes);

    const char* insSql =
        "INSERT INTO contact_phones (contact_id, phone_type, phone_value) "
        "VALUES ($1::int, $2, $3)";
    for (std::size_t i = 0; i < phones.size(); ++i) {
        const std::string typeStr = phoneTypeToDb(phones[i].type);
        const char* insParams[3] = {
            idStr.c_str(),
            typeStr.c_str(),
            phones[i].value.c_str()
        };
        PGresult* insRes = PQexecParams(conn_, insSql, 3, nullptr, insParams, nullptr, nullptr, 0);
        if (insRes == nullptr || PQresultStatus(insRes) != PGRES_COMMAND_OK) {
            lastError_ = insRes ? PQresultErrorMessage(insRes) : PQerrorMessage(conn_);
            if (insRes) {
                PQclear(insRes);
            }
            return false;
        }
        PQclear(insRes);
    }
    return true;
}

std::vector<PhoneNumber> PostgresStorage::loadPhonesForContact(Id contactId) const {
    std::vector<PhoneNumber> result;
    if (conn_ == nullptr) {
        return result;
    }
    const std::string idStr = std::to_string(contactId);
    const char* sql =
        "SELECT phone_type, phone_value FROM contact_phones "
        "WHERE contact_id = $1::int ORDER BY id ASC";
    const char* params[1] = {idStr.c_str()};
    PGresult* res = PQexecParams(conn_, sql, 1, nullptr, params, nullptr, nullptr, 0);
    if (res == nullptr || PQresultStatus(res) != PGRES_TUPLES_OK) {
        if (res) {
            PQclear(res);
        }
        return result;
    }
    const int rows = PQntuples(res);
    result.reserve(static_cast<std::size_t>(rows));
    for (int r = 0; r < rows; ++r) {
        const char* tRaw = PQgetvalue(res, r, 0);
        const char* vRaw = PQgetvalue(res, r, 1);
        PhoneNumber entry;
        entry.type = phoneTypeFromDb(tRaw ? tRaw : "");
        entry.value = vRaw ? vRaw : "";
        result.push_back(entry);
    }
    PQclear(res);
    return result;
}

bool PostgresStorage::add(const Contact& contact) {
    if (conn_ == nullptr) {
        lastError_ = "Соединение с PostgreSQL не открыто.";
        return false;
    }
    if (!execSimple(conn_, "BEGIN", lastError_)) {
        return false;
    }

    const std::string yStr = std::to_string(contact.birthDate().year);
    const std::string mStr = std::to_string(contact.birthDate().month);
    const std::string dStr = std::to_string(contact.birthDate().day);

    const char* sql =
        "INSERT INTO contacts "
        "(last_name, first_name, middle_name, address, birth_year, birth_month, birth_day, email) "
        "VALUES ($1, $2, $3, $4, $5::int, $6::int, $7::int, $8) RETURNING id";
    const char* params[8] = {
        contact.lastName().c_str(),
        contact.firstName().c_str(),
        contact.middleName().c_str(),
        contact.address().c_str(),
        yStr.c_str(),
        mStr.c_str(),
        dStr.c_str(),
        contact.email().c_str()
    };

    PGresult* res = PQexecParams(conn_, sql, 8, nullptr, params, nullptr, nullptr, 0);
    if (res == nullptr || PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0) {
        lastError_ = res ? PQresultErrorMessage(res) : PQerrorMessage(conn_);
        if (res) {
            PQclear(res);
        }
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    const Id newId = parseIntOrZero(PQgetvalue(res, 0, 0));
    PQclear(res);

    if (!replacePhones(newId, contact.phones())) {
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    if (!execSimple(conn_, "COMMIT", lastError_)) {
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    lastError_.clear();
    return true;
}

bool PostgresStorage::update(const Contact& contact) {
    if (conn_ == nullptr) {
        lastError_ = "Соединение с PostgreSQL не открыто.";
        return false;
    }
    if (!execSimple(conn_, "BEGIN", lastError_)) {
        return false;
    }

    const std::string idStr = std::to_string(contact.id());
    const std::string yStr = std::to_string(contact.birthDate().year);
    const std::string mStr = std::to_string(contact.birthDate().month);
    const std::string dStr = std::to_string(contact.birthDate().day);

    const char* sql =
        "UPDATE contacts SET "
        "last_name = $1, first_name = $2, middle_name = $3, address = $4, "
        "birth_year = $5::int, birth_month = $6::int, birth_day = $7::int, email = $8 "
        "WHERE id = $9::int";
    const char* params[9] = {
        contact.lastName().c_str(),
        contact.firstName().c_str(),
        contact.middleName().c_str(),
        contact.address().c_str(),
        yStr.c_str(),
        mStr.c_str(),
        dStr.c_str(),
        contact.email().c_str(),
        idStr.c_str()
    };

    PGresult* res = PQexecParams(conn_, sql, 9, nullptr, params, nullptr, nullptr, 0);
    if (res == nullptr || PQresultStatus(res) != PGRES_COMMAND_OK) {
        lastError_ = res ? PQresultErrorMessage(res) : PQerrorMessage(conn_);
        if (res) {
            PQclear(res);
        }
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }
    const int affected = std::atoi(PQcmdTuples(res));
    PQclear(res);

    if (affected <= 0) {
        lastError_ = "Контакт с указанным ID не найден.";
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    if (!replacePhones(contact.id(), contact.phones())) {
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    if (!execSimple(conn_, "COMMIT", lastError_)) {
        std::string unused;
        execSimple(conn_, "ROLLBACK", unused);
        return false;
    }

    lastError_.clear();
    return true;
}

bool PostgresStorage::remove(Id id) {
    if (conn_ == nullptr) {
        lastError_ = "Соединение с PostgreSQL не открыто.";
        return false;
    }
    const std::string idStr = std::to_string(id);
    const char* sql = "DELETE FROM contacts WHERE id = $1::int";
    const char* params[1] = {idStr.c_str()};
    PGresult* res = PQexecParams(conn_, sql, 1, nullptr, params, nullptr, nullptr, 0);
    if (res == nullptr || PQresultStatus(res) != PGRES_COMMAND_OK) {
        lastError_ = res ? PQresultErrorMessage(res) : PQerrorMessage(conn_);
        if (res) {
            PQclear(res);
        }
        return false;
    }
    const int affected = std::atoi(PQcmdTuples(res));
    PQclear(res);
    return affected > 0;
}

std::vector<Contact> PostgresStorage::all() const {
    std::vector<Contact> items;
    if (conn_ == nullptr) {
        return items;
    }

    const char* sql =
        "SELECT id, last_name, first_name, middle_name, address, "
        "birth_year, birth_month, birth_day, email "
        "FROM contacts ORDER BY id ASC";
    PGresult* res = PQexec(conn_, sql);
    if (res == nullptr || PQresultStatus(res) != PGRES_TUPLES_OK) {
        if (res) {
            PQclear(res);
        }
        return items;
    }

    const int rows = PQntuples(res);
    items.reserve(static_cast<std::size_t>(rows));
    for (int r = 0; r < rows; ++r) {
        Contact c;
        c.setId(parseIntOrZero(PQgetvalue(res, r, 0)));
        c.setLastName(PQgetvalue(res, r, 1));
        c.setFirstName(PQgetvalue(res, r, 2));
        c.setMiddleName(PQgetvalue(res, r, 3));
        c.setAddress(PQgetvalue(res, r, 4));
        Date bd;
        bd.year = parseIntOrZero(PQgetvalue(res, r, 5));
        bd.month = parseIntOrZero(PQgetvalue(res, r, 6));
        bd.day = parseIntOrZero(PQgetvalue(res, r, 7));
        c.setBirthDate(bd);
        c.setEmail(PQgetvalue(res, r, 8));
        c.phones() = loadPhonesForContact(c.id());
        items.push_back(c);
    }

    PQclear(res);
    return items;
}

bool PostgresStorage::byId(Id id, Contact& outContact) const {
    if (conn_ == nullptr) {
        return false;
    }
    const std::string idStr = std::to_string(id);
    const char* sql =
        "SELECT id, last_name, first_name, middle_name, address, "
        "birth_year, birth_month, birth_day, email "
        "FROM contacts WHERE id = $1::int";
    const char* params[1] = {idStr.c_str()};
    PGresult* res = PQexecParams(conn_, sql, 1, nullptr, params, nullptr, nullptr, 0);
    if (res == nullptr || PQresultStatus(res) != PGRES_TUPLES_OK || PQntuples(res) == 0) {
        if (res) {
            PQclear(res);
        }
        return false;
    }

    outContact.setId(parseIntOrZero(PQgetvalue(res, 0, 0)));
    outContact.setLastName(PQgetvalue(res, 0, 1));
    outContact.setFirstName(PQgetvalue(res, 0, 2));
    outContact.setMiddleName(PQgetvalue(res, 0, 3));
    outContact.setAddress(PQgetvalue(res, 0, 4));
    Date bd;
    bd.year = parseIntOrZero(PQgetvalue(res, 0, 5));
    bd.month = parseIntOrZero(PQgetvalue(res, 0, 6));
    bd.day = parseIntOrZero(PQgetvalue(res, 0, 7));
    outContact.setBirthDate(bd);
    outContact.setEmail(PQgetvalue(res, 0, 8));
    outContact.phones() = loadPhonesForContact(outContact.id());

    PQclear(res);
    return true;
}

} // namespace phonebook