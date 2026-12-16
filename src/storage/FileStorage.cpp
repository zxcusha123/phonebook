#include "phonebook/FileStorage.h"
#include <algorithm>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace phonebook {

namespace {

std::string escapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '|':  out += "\\p"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case ',':  out += "\\c"; break;
            case ':':  out += "\\k"; break;
            default:   out.push_back(c); break;
        }
    }
    return out;
}

std::string unescapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            ++i;
            switch (s[i]) {
                case '\\': out.push_back('\\'); break;
                case 'p':  out.push_back('|'); break;
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 'c':  out.push_back(','); break;
                case 'k':  out.push_back(':'); break;
                default:   out.push_back(s[i]); break;
            }
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::vector<std::string> splitByPipe(const std::string& line) {
    std::vector<std::string> parts;
    std::string cur;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            cur.push_back(line[i]);
            cur.push_back(line[i + 1]);
            ++i;
        } else if (line[i] == '|') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(line[i]);
        }
    }
    parts.push_back(cur);
    return parts;
}

std::vector<std::string> splitByComma(const std::string& s) {
    std::vector<std::string> parts;
    if (s.empty()) {
        return parts;
    }
    std::string cur;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            cur.push_back(s[i]);
            cur.push_back(s[i + 1]);
            ++i;
        } else if (s[i] == ',') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(s[i]);
        }
    }
    parts.push_back(cur);
    return parts;
}

} // namespace

FileStorage::FileStorage(std::string filePath)
    : filePath_(std::move(filePath)) {}

bool FileStorage::open() {
    isOpen_ = loadFromFile();
    return isOpen_;
}

void FileStorage::close() {
    if (isOpen_) {
        saveToFile();
        isOpen_ = false;
    }
}

bool FileStorage::loadFromFile() {
    contacts_.clear();
    nextId_ = 1;

    std::ifstream in(filePath_);
    if (!in.is_open()) {
        std::ofstream createFile(filePath_, std::ios::app);
        return createFile.good();
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        const auto cols = splitByPipe(line);
        if (cols.size() < 9) {
            continue;
        }

        Contact c;
        try {
            c.setId(std::stoi(cols[0]));
        } catch (...) {
            continue;
        }
        c.setLastName(unescapeField(cols[1]));
        c.setFirstName(unescapeField(cols[2]));
        c.setMiddleName(unescapeField(cols[3]));
        c.setAddress(unescapeField(cols[4]));

        Date bd{};
        try {
            bd.year = std::stoi(cols[5]);
            bd.month = std::stoi(cols[6]);
            bd.day = std::stoi(cols[7]);
        } catch (...) {
            continue;
        }
        c.setBirthDate(bd);
        c.setEmail(unescapeField(cols[8]));

        if (cols.size() >= 10 && !cols[9].empty()) {
            for (const auto& item : splitByComma(cols[9])) {
                const auto colonPos = item.find(':');
                if (colonPos != std::string::npos) {
                    PhoneType pt{};
                    const std::string typePart = item.substr(0, colonPos);
                    const std::string numPart = unescapeField(item.substr(colonPos + 1));
                    if (phoneTypeFromString(typePart, pt)) {
                        c.addPhone(pt, numPart);
                    }
                }
            }
        }

        if (c.id() >= nextId_) {
            nextId_ = c.id() + 1;
        }
        contacts_.push_back(std::move(c));
    }

    return true;
}

bool FileStorage::saveToFile() const {
    std::ofstream out(filePath_, std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    for (const auto& c : contacts_) {
        std::string phonesStr;
        for (std::size_t i = 0; i < c.phones().size(); ++i) {
            if (i > 0) {
                phonesStr += ",";
            }
            phonesStr += phoneTypeToString(c.phones()[i].type) + ":" + escapeField(c.phones()[i].value);
        }

        out << c.id() << '|'
            << escapeField(c.lastName()) << '|'
            << escapeField(c.firstName()) << '|'
            << escapeField(c.middleName()) << '|'
            << escapeField(c.address()) << '|'
            << c.birthDate().year << '|'
            << c.birthDate().month << '|'
            << c.birthDate().day << '|'
            << escapeField(c.email()) << '|'
            << phonesStr << '\n';
    }

    return out.good();
}

bool FileStorage::add(const Contact& contact) {
    if (!isOpen_) {
        return false;
    }
    Contact copy = contact;
    if (copy.id() <= 0) {
        copy.setId(nextId_++);
    } else if (copy.id() >= nextId_) {
        nextId_ = copy.id() + 1;
    }
    contacts_.push_back(std::move(copy));
    return saveToFile();
}

bool FileStorage::update(const Contact& contact) {
    if (!isOpen_) {
        return false;
    }
    auto it = std::find_if(contacts_.begin(), contacts_.end(),
                           [&](const Contact& c) { return c.id() == contact.id(); });
    if (it == contacts_.end()) {
        return false;
    }
    *it = contact;
    return saveToFile();
}

bool FileStorage::remove(Id id) {
    if (!isOpen_) {
        return false;
    }
    auto it = std::remove_if(contacts_.begin(), contacts_.end(),
                             [id](const Contact& c) { return c.id() == id; });
    if (it == contacts_.end()) {
        return false;
    }
    contacts_.erase(it, contacts_.end());
    return saveToFile();
}

std::vector<Contact> FileStorage::all() const {
    return contacts_;
}

bool FileStorage::byId(Id id, Contact& outContact) const {
    for (const auto& c : contacts_) {
        if (c.id() == id) {
            outContact = c;
            return true;
        }
    }
    return false;
}

}    // namespace phonebook
