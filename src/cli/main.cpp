#include "phonebook/Contact.h"
#include "phonebook/ContactSearch.h"
#include "phonebook/ContactSort.h"
#include "phonebook/ContactValidator.h"
#include "phonebook/FileStorage.h"
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace phonebook;

namespace {

std::string promptLine(const std::string& label) {
    std::cout << label;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

PhoneType promptPhoneType() {
    while (true) {
        std::cout << "Тип телефона (1 - Рабочий, 2 - Домашний, 3 - Служебный): ";
        std::string choice;
        std::getline(std::cin, choice);
        if (choice == "1") {
            return PhoneType::Work;
        }
        if (choice == "2") {
            return PhoneType::Home;
        }
        if (choice == "3") {
            return PhoneType::Office;
        }
        std::cout << "Неверный выбор, введите 1, 2 или 3.\n";
    }
}

void printContact(const Contact& c) {
    std::cout << "[ID: " << c.id() << "] "
              << c.lastName() << " " << c.firstName();
    if (!c.middleName().empty()) {
        std::cout << " " << c.middleName();
    }
    std::cout << "\n  Email: " << c.email()
              << "\n  Адрес: " << (c.address().empty() ? "-" : c.address())
              << "\n  Дата рождения: "
              << c.birthDate().year << "-"
              << c.birthDate().month << "-"
              << c.birthDate().day
              << "\n  Телефоны:";
    if (c.phones().empty()) {
        std::cout << " нет";
    } else {
        for (const auto& p : c.phones()) {
            std::cout << " [" << phoneTypeToString(p.type) << ": " << p.value << "]";
        }
    }
    std::cout << "\n";
}

bool readBirthDate(Date& outDate) {
    try {
        outDate.year = std::stoi(promptLine("Год рождения (ГГГГ): "));
        outDate.month = std::stoi(promptLine("Месяц рождения (1-12): "));
        outDate.day = std::stoi(promptLine("День рождения (1-31): "));
        return true;
    } catch (...) {
        std::cout << "Ошибка: дата должна содержать целые числа.\n";
        return false;
    }
}

void readPhonesLoop(Contact& draft) {
    draft.phones().clear();
    while (true) {
        const PhoneType type = promptPhoneType();
        const std::string num = ContactValidator::trim(promptLine("Номер телефона: "));
        draft.addPhone(type, num);
        const std::string more = promptLine("Добавить ещё телефон? (y/n): ");
        if (more != "y" && more != "Y") {
            break;
        }
    }
}

bool inputContactData(Contact& target, bool isEdit) {
    Contact draft = target;

    if (!isEdit) {
        draft.setLastName(ContactValidator::trim(promptLine("Фамилия*: ")));
        draft.setFirstName(ContactValidator::trim(promptLine("Имя*: ")));
        draft.setMiddleName(ContactValidator::trim(promptLine("Отчество: ")));
        draft.setAddress(ContactValidator::trim(promptLine("Адрес: ")));

        Date bd{};
        if (!readBirthDate(bd)) {
            return false;
        }
        draft.setBirthDate(bd);
        draft.setEmail(ContactValidator::removeAllSpaces(promptLine("Email*: ")));
        readPhonesLoop(draft);
    } else {
        std::string v = promptLine("Фамилия [" + draft.lastName() + "] (Enter — без изменений): ");
        if (!v.empty()) {
            draft.setLastName(ContactValidator::trim(v));
        }

        v = promptLine("Имя [" + draft.firstName() + "] (Enter — без изменений): ");
        if (!v.empty()) {
            draft.setFirstName(ContactValidator::trim(v));
        }

        v = promptLine("Отчество [" + draft.middleName() + "] (Enter — без изменений): ");
        if (!v.empty()) {
            draft.setMiddleName(ContactValidator::trim(v));
        }

        v = promptLine("Адрес [" + draft.address() + "] (Enter — без изменений): ");
        if (!v.empty()) {
            draft.setAddress(ContactValidator::trim(v));
        }

        v = promptLine("Изменить дату рождения? (y/n): ");
        if (v == "y" || v == "Y") {
            Date bd{};
            if (!readBirthDate(bd)) {
                return false;
            }
            draft.setBirthDate(bd);
        }

        v = promptLine("Email [" + draft.email() + "] (Enter — без изменений): ");
        if (!v.empty()) {
            draft.setEmail(ContactValidator::removeAllSpaces(v));
        }

        v = promptLine("Перезаписать список телефонов? (y/n): ");
        if (v == "y" || v == "Y") {
            readPhonesLoop(draft);
        }
    }

    const ValidationResult res = ContactValidator::validateContact(draft);
    if (!res.valid) {
        std::cout << "[!] Введённые значения невалидны — контакт НЕ добавлен.\n"
                  << "    Причина: " << res.error << "\n";
        return false;
    }

    target = std::move(draft);
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    const std::string dbPath = (argc > 1) ? argv[1] : "contacts.db";
    FileStorage storage(dbPath);
    if (!storage.open()) {
        std::cerr << "Не удалось открыть хранилище: " << dbPath << "\n";
        return 1;
    }

    while (true) {
        std::cout << "\n=== Телефонный справочник (CLI / File) ===\n"
                  << "1. Добавить контакт\n"
                  << "2. Показать контакты (с выбором сортировки)\n"
                  << "3. Поиск по полям\n"
                  << "4. Редактировать контакт\n"
                  << "5. Удалить контакт\n"
                  << "0. Выход\n"
                  << "Выбор: ";

        std::string cmd;
        if (!std::getline(std::cin, cmd)) {
            break;
        }

        if (cmd == "1") {
            Contact c;
            if (inputContactData(c, false)) {
                if (storage.add(c)) {
                    std::cout << "Контакт сохранён.\n";
                } else {
                    std::cout << "Ошибка сохранения контакта.\n";
                }
            }
        } else if (cmd == "2") {
            std::vector<Contact> list = storage.all();
            std::cout << "Сортировать по: 1-Фамилия, 2-Имя, 3-Отчество, 4-Email, 5-Дата рождения, 0-Без сортировки: ";
            std::string sField;
            std::getline(std::cin, sField);

            SortField field = SortField::LastName;
            bool needSort = true;
            if (sField == "1") {
                field = SortField::LastName;
            } else if (sField == "2") {
                field = SortField::FirstName;
            } else if (sField == "3") {
                field = SortField::MiddleName;
            } else if (sField == "4") {
                field = SortField::Email;
            } else if (sField == "5") {
                field = SortField::BirthDate;
            } else {
                needSort = false;
            }

            if (needSort) {
                std::cout << "Порядок: 1-По возрастанию, 2-По убыванию: ";
                std::string sOrder;
                std::getline(std::cin, sOrder);
                const SortOrder order = (sOrder == "2") ? SortOrder::Desc : SortOrder::Asc;
                ContactSort::sort(list, field, order);
            }

            if (list.empty()) {
                std::cout << "Список контактов пуст.\n";
            } else {
                for (const auto& c : list) {
                    printContact(c);
                }
            }
        } else if (cmd == "3") {
            ContactQuery q;
            q.lastName = promptLine("Фильтр — Фамилия: ");
            q.firstName = promptLine("Фильтр — Имя: ");
            q.middleName = promptLine("Фильтр — Отчество: ");
            q.email = promptLine("Фильтр — Email: ");
            q.phone = promptLine("Фильтр — Телефон: ");
            q.address = promptLine("Фильтр — Адрес: ");

            const std::vector<Contact> found = ContactSearch::search(storage.all(), q);
            if (found.empty()) {
                std::cout << "Совпадений не найдено.\n";
            } else {
                for (const auto& c : found) {
                    printContact(c);
                }
            }
        } else if (cmd == "4") {
            int id = 0;
            try {
                id = std::stoi(promptLine("Введите ID контакта для редактирования: "));
            } catch (...) {
                std::cout << "Некорректный ID.\n";
                continue;
            }
            Contact updated;
            if (!storage.byId(id, updated)) {
                std::cout << "Контакт с ID " << id << " не найден.\n";
                continue;
            }
            if (inputContactData(updated, true)) {
                if (storage.update(updated)) {
                    std::cout << "Контакт обновлён.\n";
                } else {
                    std::cout << "Ошибка обновления.\n";
                }
            }
        } else if (cmd == "5") {
            int id = 0;
            try {
                id = std::stoi(promptLine("Введите ID контакта для удаления: "));
            } catch (...) {
                std::cout << "Некорректный ID.\n";
                continue;
            }
            if (storage.remove(id)) {
                std::cout << "Контакт удалён.\n";
            } else {
                std::cout << "Контакт с ID " << id << " не найден.\n";
            }
        } else if (cmd == "0") {
            break;
        } else {
            std::cout << "Неизвестная команда.\n";
        }
    }

    storage.close();
    return 0;
}
