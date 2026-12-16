#pragma once

#include "phonebook/PhoneNumber.h"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace phonebook {

struct Date {
    int year{0};
    int month{0};
    int day{0};

    bool operator==(const Date& other) const noexcept {
        return year == other.year && month == other.month && day == other.day;
    }

    bool operator!=(const Date& other) const noexcept {
        return !(*this == other);
    }

    bool operator<(const Date& other) const noexcept {
        if (year != other.year) {
            return year < other.year;
        }
        if (month != other.month) {
            return month < other.month;
        }
        return day < other.day;
    }
};

class Contact {
public:
    using Id = int;

    Contact() = default;

    Id id() const noexcept { return id_; }
    void setId(Id id) noexcept { id_ = id; }

    const std::string& firstName() const noexcept { return firstName_; }
    void setFirstName(std::string value) { firstName_ = std::move(value); }

    const std::string& lastName() const noexcept { return lastName_; }
    void setLastName(std::string value) { lastName_ = std::move(value); }

    const std::string& middleName() const noexcept { return middleName_; }
    void setMiddleName(std::string value) { middleName_ = std::move(value); }

    const std::string& address() const noexcept { return address_; }
    void setAddress(std::string value) { address_ = std::move(value); }

    const Date& birthDate() const noexcept { return birthDate_; }
    void setBirthDate(const Date& date) noexcept { birthDate_ = date; }

    const std::string& email() const noexcept { return email_; }
    void setEmail(std::string value) { email_ = std::move(value); }

    const std::vector<PhoneNumber>& phones() const noexcept { return phones_; }
    std::vector<PhoneNumber>& phones() noexcept { return phones_; }
    void setPhones(std::vector<PhoneNumber> phones) { phones_ = std::move(phones); }

    void addPhone(const PhoneNumber& phone);
    void addPhone(PhoneType type, std::string value);
    bool removePhone(std::size_t index);

private:
    Id id_{0};
    std::string firstName_;
    std::string lastName_;
    std::string middleName_;
    std::string address_;
    Date birthDate_{};
    std::string email_;
    std::vector<PhoneNumber> phones_;
};

} // namespace phonebook