CREATE TABLE IF NOT EXISTS contacts (
    id SERIAL PRIMARY KEY,
    last_name TEXT NOT NULL,
    first_name TEXT NOT NULL,
    middle_name TEXT NOT NULL DEFAULT '',
    address TEXT NOT NULL DEFAULT '',
    birth_year INT NOT NULL,
    birth_month INT NOT NULL,
    birth_day INT NOT NULL,
    email TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS contact_phones (
    id SERIAL PRIMARY KEY,
    contact_id INT NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,
    phone_type TEXT NOT NULL,
    phone_value TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_contact_phones_contact_id ON contact_phones(contact_id);

INSERT INTO contacts
    (last_name, first_name, middle_name, address, birth_year, birth_month, birth_day, email)
SELECT 'Иванов', 'Иван', 'Иванович', 'Москва', 1990, 5, 12, 'ivanov@example'
WHERE NOT EXISTS (SELECT 1 FROM contacts WHERE email = 'ivanov@example');

INSERT INTO contact_phones (contact_id, phone_type, phone_value)
SELECT id, 'Work', '+7(812)123-45-67'
FROM contacts
WHERE email = 'ivanov@example'
  AND NOT EXISTS (
      SELECT 1 FROM contact_phones
      WHERE contact_id = contacts.id AND phone_value = '+7(812)123-45-67'
  );

INSERT INTO contacts
    (last_name, first_name, middle_name, address, birth_year, birth_month, birth_day, email)
SELECT 'Петрова', 'Анна', 'Сергеевна', 'Санкт-Петербург', 1995, 8, 24, 'petrova@example'
WHERE NOT EXISTS (SELECT 1 FROM contacts WHERE email = 'petrova@example');

INSERT INTO contact_phones (contact_id, phone_type, phone_value)
SELECT id, 'Home', '8(911)1234567'
FROM contacts
WHERE email = 'petrova@example'
  AND NOT EXISTS (
      SELECT 1 FROM contact_phones
      WHERE contact_id = contacts.id AND phone_value = '8(911)1234567'
  );
