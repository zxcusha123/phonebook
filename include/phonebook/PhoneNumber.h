#pragma once

#include <string>

namespace phonebook {

enum class PhoneType {
    Work,
    Home,
    Office
};

struct PhoneNumber {
    PhoneType type{PhoneType::Work};
    std::string value;
};

std::string phoneTypeToString(PhoneType type);
bool phoneTypeFromString(const std::string& str, PhoneType& outType);

} // namespace phonebook
