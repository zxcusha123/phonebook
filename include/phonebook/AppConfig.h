#pragma once

#include <string>

namespace phonebook {

struct DbConfig {
    std::string host = "127.0.0.1";
    std::string port = "5432";
    std::string name = "phonebook";
    std::string user = "postgres";
    std::string password;
    std::string sslmode = "prefer";
};

class AppConfig {
public:
    static bool loadFromFile(const std::string& path, DbConfig& outConfig, std::string& outError);
    static void applyEnvironmentOverrides(DbConfig& config);
    static std::string buildConnInfo(const DbConfig& config);
};

} // namespace phonebook
