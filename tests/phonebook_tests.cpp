#include "phonebook/ContactSearch.h"
#include "phonebook/ContactSort.h"
#include "phonebook/ContactValidator.h"
#include "phonebook/FileStorage.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace phonebook;

namespace {

int failures = 0;

void check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
    } else {
        std::cerr << "[FAIL] " << name << "\n";
        ++failures;
    }
}

Contact makeContact(int id, const std::string& lastName) {
    Contact c;
    c.setId(id);
    c.setLastName(lastName);
    c.setFirstName("Иван");
    c.setMiddleName("Иванович");
    c.setAddress("Санкт-Петербург");
    c.setEmail("ivan@example");
    c.setBirthDate(Date{1995, 4, 10});
    c.addPhone(PhoneType::Work, "+7(999)123-45-67");
    return c;
}

void testValidation() {
    Contact c = makeContact(1, "Петров");
    c.phones()[0].type = PhoneType::Work;
    check(ContactValidator::validateContact(c).valid,
          "valid contact passes validation");

    c.setEmail("invalid");
    check(!ContactValidator::validateContact(c).valid,
          "invalid email fails validation");
}

void testSearchAndSort() {
    std::vector<Contact> contacts;
    contacts.push_back(makeContact(1, "Петров"));
    contacts.push_back(makeContact(2, "Алексеев"));
    contacts.push_back(makeContact(3, "Сидоров"));

    ContactQuery query;
    query.lastName = "ет";
    const std::vector<Contact> found = ContactSearch::search(contacts, query);
    check(found.size() == 1 && found[0].lastName() == "Петров",
          "contact search filters by last name");

    ContactSort::sort(contacts, SortField::LastName, SortOrder::Asc);
    check(contacts[0].lastName() == "Алексеев",
          "contact sort orders last names ascending");
}

void testFileStorage() {
    const char* path = "phonebook_test_contacts.txt";
    std::remove(path);

    FileStorage storage(path);
    check(storage.open(), "file storage opens");

    Contact c = makeContact(0, "Тестов");
    check(storage.add(c), "file storage adds contact");

    Contact loaded;
    check(storage.byId(1, loaded) && loaded.lastName() == "Тестов",
          "file storage retrieves contact by id");

    loaded.setAddress("Москва");
    check(storage.update(loaded), "file storage updates contact");

    check(storage.remove(1), "file storage removes contact");
    storage.close();
    std::remove(path);
}

} // namespace

int main() {
    testValidation();
    testSearchAndSort();
    testFileStorage();
    std::cout << "Failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
