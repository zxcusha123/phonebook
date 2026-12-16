#include "phonebook/ContactSort.h"
#include <algorithm>

namespace phonebook {

namespace {

int compareDates(const Date& a, const Date& b) noexcept {
    if (a < b) {
        return -1;
    }
    if (b < a) {
        return 1;
    }
    return 0;
}

int compareField(const Contact& a, const Contact& b, SortField field) {
    switch (field) {
        case SortField::LastName:
            if (a.lastName() != b.lastName()) {
                return (a.lastName() < b.lastName()) ? -1 : 1;
            }
            return 0;
        case SortField::FirstName:
            if (a.firstName() != b.firstName()) {
                return (a.firstName() < b.firstName()) ? -1 : 1;
            }
            return 0;
        case SortField::MiddleName:
            if (a.middleName() != b.middleName()) {
                return (a.middleName() < b.middleName()) ? -1 : 1;
            }
            return 0;
        case SortField::Email:
            if (a.email() != b.email()) {
                return (a.email() < b.email()) ? -1 : 1;
            }
            return 0;
        case SortField::BirthDate:
            return compareDates(a.birthDate(), b.birthDate());
    }
    return 0;
}

} // namespace

void ContactSort::sort(std::vector<Contact>& contacts,
                       SortField field,
                       SortOrder order) {
    std::stable_sort(contacts.begin(), contacts.end(),
                     [field, order](const Contact& a, const Contact& b) {
                         const int cmp = compareField(a, b, field);
                         if (cmp == 0) {
                             return false;
                         }
                         return (order == SortOrder::Asc) ? (cmp < 0) : (cmp > 0);
                     });
}

} // namespace phonebook
