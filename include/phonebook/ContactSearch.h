#pragma once

#include "phonebook/Contact.h"
#include <string>
#include <vector>

namespace phonebook {

struct ContactQuery {
    std::string lastName;
    std::string firstName;
    std::string middleName;
    std::string email;
    std::string phone;
    std::string address;
};

class ContactSearch {
public:
    static std::vector<Contact> search(const std::vector<Contact>& contacts,
                                       const ContactQuery& query);
};

} // namespace phonebook
