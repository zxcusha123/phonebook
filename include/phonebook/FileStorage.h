#pragma once

#include "phonebook/ContactStorage.h"
#include <string>
#include <vector>

namespace phonebook {

class FileStorage : public IContactStorage {
public:
    explicit FileStorage(std::string filePath);

    bool open() override;
    void close() override;

    bool add(const Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(Id id) override;

    std::vector<Contact> all() const override;
    bool byId(Id id, Contact& outContact) const override;


    const std::string& filePath() const noexcept { return filePath_; }

private:
    bool loadFromFile();
    bool saveToFile() const;

    std::string filePath_;
    bool isOpen_{false};
    Id nextId_{1};
    std::vector<Contact> contacts_;
};

} // namespace phonebook
