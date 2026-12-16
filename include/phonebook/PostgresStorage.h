#pragma once

#include "phonebook/AppConfig.h"
#include "phonebook/ContactStorage.h"
#include "phonebook/PhoneNumber.h"
#include <string>
#include <vector>

struct pg_conn;

namespace phonebook {

class PostgresStorage : public IContactStorage {
public:
    explicit PostgresStorage(const DbConfig& config);
    ~PostgresStorage() override;

    bool open() override;
    void close() override;

    bool add(const Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(Id id) override;

    std::vector<Contact> all() const override;
    bool byId(Id id, Contact& outContact) const override;

    std::string lastError() const { return lastError_; }

private:
    bool ensureSchema();
    bool replacePhones(Id contactId, const std::vector<PhoneNumber>& phones);
    std::vector<PhoneNumber> loadPhonesForContact(Id contactId) const;

    DbConfig config_;
    pg_conn* conn_ = nullptr;
    mutable std::string lastError_;
};

} // namespace phonebook
