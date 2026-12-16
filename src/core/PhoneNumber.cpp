#include "phonebook/PhoneNumber.h"

namespace phonebook {

std::string phoneTypeToString(PhoneType type) {
    switch (type) {
        case PhoneType::Work:   return "Work";
        case PhoneType::Home:   return "Home";
        case PhoneType::Office: return "Office";
    }
    return "Work";
}

bool phoneTypeFromString(const std::string& str, PhoneType& outType) {
    if (str == "Work" || str == "work" || str == "Рабочий" || str == "рабочий") {
        outType = PhoneType::Work;
        return true;
    }
    if (str == "Home" || str == "home" || str == "Домашний" || str == "домашний") {
        outType = PhoneType::Home;
        return true;
    }
    if (str == "Office" || str == "office" || str == "Служебный" || str == "служебный") {
        outType = PhoneType::Office;
        return true;
    }
    return false;
}

} // namespace phonebook
