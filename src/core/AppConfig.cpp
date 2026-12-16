#include "phonebook/AppConfig.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace phonebook {

namespace {

std::string trimCopy(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])) != 0) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])) != 0) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string getEnvStr(const char* name) {
#if defined(_MSC_VER)
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, name) == 0 && buf != nullptr) {
        std::string val(buf);
        free(buf);
        return val;
    }
    return {};
#else
    const char* val = std::getenv(name);
    return val ? std::string(val) : std::string();
#endif
}

std::string escapeConnInfoValue(const std::string& raw) {
    std::string out;
    out.reserve(raw.size() + 4);
    out.push_back('\'');
    for (char ch : raw) {
        if (ch == '\\' || ch == '\'') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    out.push_back('\'');
    return out;
}

} // namespace

bool AppConfig::loadFromFile(const std::string& path, DbConfig& outConfig, std::string& outError) {
    std::ifstream in(path);
    if (!in.is_open()) {
        outError = "Не удалось открыть файл конфигурации: " + path;
        return false;
    }

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        const std::string clean = trimCopy(line);
        if (clean.empty() || clean[0] == '#' || clean[0] == ';') {
            continue;
        }
        const std::size_t eqPos = clean.find('=');
        if (eqPos == std::string::npos) {
            outError = "Ошибка синтаксиса в " + path + " (строка " + std::to_string(lineNo) + ")";
            return false;
        }
        const std::string key = trimCopy(clean.substr(0, eqPos));
        const std::string val = trimCopy(clean.substr(eqPos + 1));

        if (key == "db.host") {
            outConfig.host = val;
        } else if (key == "db.port") {
            outConfig.port = val;
        } else if (key == "db.name") {
            outConfig.name = val;
        } else if (key == "db.user") {
            outConfig.user = val;
        } else if (key == "db.password") {
            outConfig.password = val;
        } else if (key == "db.sslmode") {
            outConfig.sslmode = val;
        }
    }

    return true;
}

void AppConfig::applyEnvironmentOverrides(DbConfig& config) {
    const std::string host = getEnvStr("PHONEBOOK_DB_HOST");
    const std::string port = getEnvStr("PHONEBOOK_DB_PORT");
    const std::string name = getEnvStr("PHONEBOOK_DB_NAME");
    const std::string user = getEnvStr("PHONEBOOK_DB_USER");
    const std::string pass = getEnvStr("PHONEBOOK_DB_PASSWORD");
    const std::string ssl = getEnvStr("PHONEBOOK_DB_SSLMODE");

    if (!host.empty()) {
        config.host = host;
    }
    if (!port.empty()) {
        config.port = port;
    }
    if (!name.empty()) {
        config.name = name;
    }
    if (!user.empty()) {
        config.user = user;
    }
    if (!pass.empty()) {
        config.password = pass;
    }
    if (!ssl.empty()) {
        config.sslmode = ssl;
    }
}

std::string AppConfig::buildConnInfo(const DbConfig& config) {
    std::ostringstream oss;
    oss << "host=" << escapeConnInfoValue(config.host)
        << " port=" << escapeConnInfoValue(config.port)
        << " dbname=" << escapeConnInfoValue(config.name)
        << " user=" << escapeConnInfoValue(config.user)
        << " password=" << escapeConnInfoValue(config.password)
        << " sslmode=" << escapeConnInfoValue(config.sslmode);
    return oss.str();
}

} // namespace phonebook
