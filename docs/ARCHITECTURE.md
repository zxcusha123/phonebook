# Архитектура проекта «Телефонный справочник» (Задача 0)

Документ описывает структуру кода, каталоги, названия и назначение классов.
Реализация будет выполняться в Задаче 1 (CLI, файловое хранилище, без Qt) и
Задаче 2 (Qt-интерфейс, добавление хранилища PostgreSQL параллельно файловому).

## 1. Структура каталогов

```
phonebook/
├── AGENTS.md                  # правила работы в репозитории
├── SPEC.md                    # техническое задание
├── docs/
│   └── ARCHITECTURE.md        # этот документ
├── include/phonebook/         # публичные заголовки (общие для CLI и Qt)
│   ├── Contact.h
│   ├── PhoneNumber.h
│   ├── ContactValidator.h
│   ├── ContactStorage.h       # абстрактный интерфейс хранилища
│   ├── FileStorage.h
│   ├── PostgresStorage.h      # Задача 2
│   ├── ContactSearch.h
│   ├── ContactSort.h
│   └── AppConfig.h
├── src/
│   ├── core/                  # реализация модели, валидации, поиска/сортировки
│   │   ├── Contact.cpp
│   │   ├── PhoneNumber.cpp
│   │   ├── ContactValidator.cpp
│   │   ├── ContactSearch.cpp
│   │   └── ContactSort.cpp
│   ├── storage/               # бэкенды хранилища
│   │   ├── FileStorage.cpp
│   │   └── PostgresStorage.cpp  # Задача 2
│   ├── cli/                   # Задача 1: консольное приложение (без Qt)
│   │   └── main.cpp
│   └── qt/                    # Задача 2: GUI
│       ├── main.cpp
│       ├── ContactTableModel.h / .cpp   # QAbstractTableModel над IStorage
│       ├── MainWindow.h / .cpp          # QTableView, панель поиска/сортировки
│       └── ContactDialog.h / .cpp       # добавление/редактирование контакта
├── tests/                     # юнит-тесты валидации, поиска, сортировки, хранилищ
├── CMakeLists.txt             # общий сборочный скрипт (опции BUILD_CLI / BUILD_QT)
└── config/
    └── app.conf               # конфигурация: выбор бэкенда (file | postgres), параметры БД
```

Принцип: ядро (`include/phonebook` + `src/core` + `src/storage`) не зависит от Qt
и переиспользуется и в CLI (Задача 1), и в GUI (Задача 2). Qt-слой — тонкая
обвязка над ядром.

## 2. Модель данных

### `PhoneNumber`
- Поля: `PhoneType type` (enum: `Work`, `Home`, `Office` — рабочий, домашний, служебный), `QString`/`std::string value`.
- Хранит любое количество номеров на контакт (в `Contact` — вектор).

### `Contact`
- Поля: `firstName`, `lastName`, `middleName`, `address`, `birthDate`
  (в Qt — `QDate`, в CLI — структура `Date { int y, m, d; }`), `email`,
  `std::vector<PhoneNumber> phones`.
- Идентификатор: `id` (в PostgreSQL — первичный ключ; в файловом хранилище — позиция/ключ записи).
- Методы: геттеры/сеттеры всех полей, `addPhone`, `removePhone`.

## 3. Валидация — `ContactValidator`

Класс-статический набор методов (без состояния), возвращает `ValidationResult`
(флаг успеха + текст ошибки). Правила из SPEC.md:

| Метод | Ответственность |
|---|---|
| `validateName(const QString&)` | ФИО: только буквы, цифры, дефис, пробел; начинается с буквы; не начинается/заканчивается дефисом; trim незначащих пробелов. |
| `validatePhone(const QString&)` | Строгое соответствие одному из 6 форматов: `+78121234567`, `88121234567`, `+7(812)1234567`, `8(812)1234567`, `+7(812)123-45-67`, `8(812)123-45-67` (регулярное выражение). |
| `validateBirthDate(...)` | Дата строго меньше текущей; месяц 1–12; день 1–31 с учётом длины месяца и високосных годов. |
| `validateEmail(const QString&)` | Удаление всех незначащих пробелов (включая пробелы до/после `@`), затем проверка: латиница/цифры + `@` + домен. |
| `validateContact(const Contact&)` | Композитная проверка: обязательны Имя, Фамилия, email, минимум 1 телефон; вызывает остальные методы. |

В CLI-версии регулярные выражения реализуются через `std::regex` (C++17);
в Qt-версии допускается `QRegularExpression` и визуальный контроль через
`QDateEdit`/`QCalendarWidget` плюс программная проверка.

## 4. Хранилища

### `IContactStorage` (абстрактный интерфейс, `include/phonebook/ContactStorage.h`)
```
virtual bool add(const Contact&) = 0;
virtual bool remove(Id) = 0;
virtual bool update(const Contact&) = 0;
virtual std::vector<Contact> all() const = 0;
virtual std::optional<Contact> byId(Id) const = 0;
virtual bool open() = 0;  virtual void close() = 0;
```
Единый контракт для обоих бэкендов; CLI и Qt-слой работают только через него.

### `FileStorage` (Задача 1)
- Реализует `IContactStorage`; хранит контакты в текстовом файле (формат: по одной записи на контакт, поля разделены, телефоны — через запятую с указанием типа).
- Загружает файл в память при `open()`, сохраняет при изменениях.
- **Удаляться в Задаче 2 не будет** — остаётся рабочим бэкендом по умолчанию.

### `PostgresStorage` (Задача 2, добавляется параллельно файловому)
- Реализует `IContactStorage`; таблицы `contacts` и `phones`
  (`contacts.id serial primary key`, `phones.contact_id fk`, `phones.type`, `phones.number`).
- Библиотека: libpq (или QtSql/QSQLDatabase — на выбор при реализации).

### `AppConfig`
- Чтение `config/app.conf` (простой формат `ключ=значение`): `storage=file|postgres`,
  путь к файлу, хост/порт/БД/пользователь PostgreSQL.
- Переопределение: аргументы командной строки CLI и/или параметр сборки CMake.

## 5. Поиск и сортировка

### `ContactSearch`
- `search(const ContactQuery&)` — поиск сразу по нескольким полям
  (фамилия, имя, отчество, email, телефон, адрес).
- `ContactQuery`: набор непустых критериев + логика «AND» между полями,
  регистронезависимое подстрочное сопоставление.
- Возвращает `std::vector<Contact>` (в Qt — используется моделью/прокси-моделью).

### `ContactSort`
- `SortField` (enum: `LastName`, `FirstName`, `MiddleName`, `Email`, `BirthDate`),
  `SortOrder` (`Asc`/`Desc`).
- `sort(std::vector<Contact>&, SortField, SortOrder)` — стабильная сортировка;
  в Qt прокси-модель `QSortFilterProxyModel` использует те же правила,
  `QTableView` сортирует по клику на заголовок колонки.

## 6. Интерфейс (Задача 2, Qt)

- `ContactTableModel` (`QAbstractTableModel`): данные из `IContactStorage`,
  колонки — поля контакта; телефоны отображаются списком в одной ячейке.
- `MainWindow`: `QTableView` + панель поиска (несколько полей), комбобокс
  сортировки, кнопки «Добавить / Изменить / Удалить».
- `ContactDialog`: форма редактирования всех полей, `QDateEdit` для даты
  рождения, список телефонов с выбором типа; перед сохранением вызывает
  `ContactValidator::validateContact`.
- Выбор бэкенда (`FileStorage` или `PostgresStorage`) выполняется в `main.cpp`
  по `AppConfig` — UI от выбора не зависит.

## 7. Ограничения по задачам (из AGENTS.md)

- Задача 1: ядро и CLI — только C++17, без Qt.
- Задача 2: Qt 5.14.2 + PostgreSQL; файловое хранилище сохраняется;
  бэкенд выбирается через `config/app.conf`, аргумент `main` или параметр сборки.
- Ветки: `task-1-cli-file`, `task-2-qt-postgres` — от актуального `main`.