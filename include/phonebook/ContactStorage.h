#pragma once

#include "phonebook/Contact.h"
#include <vector>

namespace phonebook {

class IContactStorage {
public:
    using Id = Contact::Id;

    virtual ~IContactStorage() = default;

    virtual bool open() = 0;
    virtual void close() = 0;

    virtual bool add(const Contact& contact) = 0;
    virtual bool update(const Contact& contact) = 0;
    virtual bool remove(Id id) = 0;

    virtual std::vector<Contact> all() const = 0;
    virtual bool byId(Id id, Contact& outContact) const = 0;
};

} // namespace phonebook
