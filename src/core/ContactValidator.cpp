#include "phonebook/ContactValidator.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <ctime>
#include <regex>
#include <utility>

namespace phonebook {

namespace {

bool isLeapYear(int year) noexcept {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) noexcept {
    switch (month) {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;
        case 4:
        case 6:
        case 9:
        case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}

Date currentLocalDate() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#if defined(_MSC_VER)
    localtime_s(&tm, &tt);
#else
    const std::tm* tmp = std::localtime(&tt);
    if (tmp != nullptr) {
        tm = *tmp;
    }
#endif
    return Date{tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday};
}

bool isUtf8AlphaStart(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    const unsigned char c = static_cast<unsigned char>(s.front());
    if (c < 0x80) {
        return std::isalpha(c) != 0;
    }
    // Многобайтовые последовательности UTF-8 (например, кириллица) начинаются с байта >= 0xC2
    return c >= 0xC2;
}

bool hasOnlyAllowedNameChars(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            if (!(std::isalnum(c) || c == ' ' || c == '-')) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

std::string ContactValidator::trim(const std::string& input) {
    auto isSpace = [](unsigned char ch) { return std::isspace(ch) != 0; };
    const auto start = std::find_if_not(input.begin(), input.end(), isSpace);
    if (start == input.end()) {
        return {};
    }
    const auto end = std::find_if_not(input.rbegin(), input.rend(), isSpace).base();
    return std::string(start, end);
}

std::string ContactValidator::removeAllSpaces(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (unsigned char ch : input) {
        if (!std::isspace(ch)) {
            out.push_back(static_cast<char>(ch));
        }
    }
    return out;
}

ValidationResult ContactValidator::validateName(const std::string& name, bool allowEmpty) {
    const std::string trimmed = trim(name);
    if (trimmed.empty()) {
        if (allowEmpty) {
            return ValidationResult::ok();
        }
        return ValidationResult::fail("Поле не может быть пустым.");
    }

    if (trimmed.front() == '-' || trimmed.back() == '-') {
        return ValidationResult::fail("Значение не должно начинаться или заканчиваться дефисом.");
    }

    if (!isUtf8AlphaStart(trimmed)) {
        return ValidationResult::fail("Значение должно начинаться с буквы.");
    }

    if (!hasOnlyAllowedNameChars(trimmed)) {
        return ValidationResult::fail("Допускаются только буквы, цифры, пробел и дефис.");
    }

    return ValidationResult::ok();
}

ValidationResult ContactValidator::validatePhone(const std::string& phone) {
    static const std::regex kPhoneRegex(
        R"(^(?:\+7|8)(?:\d{10}|\(\d{3}\)\d{7}|\(\d{3}\)\d{3}-\d{2}-\d{2})$)"
    );
    const std::string cleaned = trim(phone);
    if (!std::regex_match(cleaned, kPhoneRegex)) {
        return ValidationResult::fail(
            "Телефон должен соответствовать одному из форматов: "
            "+78121234567, 88121234567, +7(812)1234567, 8(812)1234567, "
            "+7(812)123-45-67, 8(812)123-45-67."
        );
    }
    return ValidationResult::ok();
}

ValidationResult ContactValidator::validateBirthDate(const Date& date) {
    if (date.year <= 0 || date.month < 1 || date.month > 12) {
        return ValidationResult::fail("Некорректный год или месяц даты рождения.");
    }

    const int maxDay = daysInMonth(date.year, date.month);
    if (date.day < 1 || date.day > maxDay) {
        return ValidationResult::fail("Некорректный день для указанного месяца и года.");
    }

    const Date today = currentLocalDate();
    if (!(date < today)) {
        return ValidationResult::fail("Дата рождения должна быть меньше текущей даты.");
    }

    return ValidationResult::ok();
}

ValidationResult ContactValidator::validateEmail(const std::string& email) {
    static const std::regex kEmailRegex(R"(^[A-Za-z0-9]+@[A-Za-z0-9]+$)");
    const std::string normalized = removeAllSpaces(email);
    if (!std::regex_match(normalized, kEmailRegex)) {
        return ValidationResult::fail(
            "Email должен состоять из латинских букв и цифр, символа '@' и домена из латинских букв и цифр."
        );
    }
    return ValidationResult::ok();
}

ValidationResult ContactValidator::validateContact(const Contact& contact) {
    const ValidationResult rFirst = validateName(contact.firstName(), false);
    if (!rFirst.valid) {
        return ValidationResult::fail("Имя: " + rFirst.error);
    }
    const ValidationResult rLast = validateName(contact.lastName(), false);
    if (!rLast.valid) {
        return ValidationResult::fail("Фамилия: " + rLast.error);
    }
    const ValidationResult rMiddle = validateName(contact.middleName(), true);
    if (!rMiddle.valid) {
        return ValidationResult::fail("Отчество: " + rMiddle.error);
    }
    if (!contact.address().empty()) {
        const ValidationResult rAddr = validateName(contact.address(), true);
        if (!rAddr.valid) {
            return ValidationResult::fail("Адрес: " + rAddr.error);
        }
    }
    if (contact.birthDate() != Date{}) {
        const ValidationResult rBirth = validateBirthDate(contact.birthDate());
        if (!rBirth.valid) {
            return ValidationResult::fail("Дата рождения: " + rBirth.error);
        }
    }
    const ValidationResult rEmail = validateEmail(contact.email());
    if (!rEmail.valid) {
        return ValidationResult::fail("Email: " + rEmail.error);
    }
    if (contact.phones().empty()) {
        return ValidationResult::fail("Необходимо указать хотя бы один телефон.");
    }
    for (std::size_t i = 0; i < contact.phones().size(); ++i) {
        const ValidationResult rPhone = validatePhone(contact.phones()[i].value);
        if (!rPhone.valid) {
            return ValidationResult::fail(
                "Телефон #" + std::to_string(i + 1) + ": " + rPhone.error
            );
        }
    }
    return ValidationResult::ok();
}

} // namespace phonebook
