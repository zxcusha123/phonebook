#include "phonebook/ContactSearch.h"
#include <cctype>
#include <string>
#include <vector>

namespace phonebook {

namespace {

std::string toLowerAscii(const std::string& s) {
    std::string out = s;
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

bool containsSubstr(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return toLowerAscii(haystack).find(toLowerAscii(needle)) != std::string::npos;
}

bool matchesAnyPhone(const Contact& contact, const std::string& phoneFilter) {
    if (phoneFilter.empty()) {
        return true;
    }
    for (const auto& p : contact.phones()) {
        if (containsSubstr(p.value, phoneFilter)) {
            return true;
        }
    }
    return false;
}

} // namespace

std::vector<Contact> ContactSearch::search(const std::vector<Contact>& contacts,
                                           const ContactQuery& query) {
    std::vector<Contact> result;
    for (const auto& c : contacts) {
        if (!containsSubstr(c.lastName(), query.lastName)) {
            continue;
        }
        if (!containsSubstr(c.firstName(), query.firstName)) {
            continue;
        }
        if (!containsSubstr(c.middleName(), query.middleName)) {
            continue;
        }
        if (!containsSubstr(c.email(), query.email)) {
            continue;
        }
        if (!containsSubstr(c.address(), query.address)) {
            continue;
        }
        if (!matchesAnyPhone(c, query.phone)) {
            continue;
        }
        result.push_back(c);
    }
    return result;
}

} // namespace phonebook
