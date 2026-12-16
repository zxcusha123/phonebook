#pragma once

#include "phonebook/Contact.h"
#include <vector>

namespace phonebook {

enum class SortField {
    LastName,
    FirstName,
    MiddleName,
    Email,
    BirthDate
};

enum class SortOrder {
    Asc,
    Desc
};

class ContactSort {
public:
    static void sort(std::vector<Contact>& contacts,
                     SortField field,
                     SortOrder order = SortOrder::Asc);
};

} // namespace phonebook
