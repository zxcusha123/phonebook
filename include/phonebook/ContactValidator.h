#pragma once

#include "phonebook/Contact.h"
#include <string>

namespace phonebook {

struct ValidationResult {
    bool valid{false};
    std::string error;

    static ValidationResult ok() {
        return ValidationResult{true, {}};
    }

    static ValidationResult fail(std::string msg) {
        return ValidationResult{false, std::move(msg)};
    }
};

class ContactValidator {
public:
    static std::string trim(const std::string& input);
    static std::string removeAllSpaces(const std::string& input);

    static ValidationResult validateName(const std::string& name, bool allowEmpty = false);
    static ValidationResult validatePhone(const std::string& phone);
    static ValidationResult validateBirthDate(const Date& date);
    static ValidationResult validateEmail(const std::string& email);
    static ValidationResult validateContact(const Contact& contact);
};

} // namespace phonebook
