
#include "phonebook/Contact.h"
#include <cstddef>
#include <utility>

namespace phonebook {

void Contact::addPhone(const PhoneNumber& phone) {
    phones_.push_back(phone);
}

void Contact::addPhone(PhoneType type, std::string value) {
    phones_.push_back(PhoneNumber{type, std::move(value)});
}

bool Contact::removePhone(std::size_t index) {
    if (index >= phones_.size()) {
        return false;
    }
    phones_.erase(phones_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

} // namespace phonebook