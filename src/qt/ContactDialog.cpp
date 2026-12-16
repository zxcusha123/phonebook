#include "phonebook/qt/ContactDialog.h"
#include "phonebook/ContactValidator.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace phonebook::qtgui {

ContactDialog::ContactDialog(QWidget* parent)
    : QDialog(parent) {
    buildUi();
    setWindowTitle(QStringLiteral("Новый контакт"));
}

ContactDialog::ContactDialog(const Contact& existing, QWidget* parent)
    : QDialog(parent), hasExistingId_(true), existingId_(existing.id()) {
    buildUi();
    setWindowTitle(QStringLiteral("Редактирование контакта"));
    populateFromContact(existing);
}

void ContactDialog::buildUi() {
    resize(480, 500);

    auto* mainLayout = new QVBoxLayout(this);
    auto* formLayout = new QFormLayout();

    lastNameEdit_ = new QLineEdit(this);
    firstNameEdit_ = new QLineEdit(this);
    middleNameEdit_ = new QLineEdit(this);
    emailEdit_ = new QLineEdit(this);
    addressEdit_ = new QLineEdit(this);

    formLayout->addRow(QStringLiteral("Фамилия*:"), lastNameEdit_);
    formLayout->addRow(QStringLiteral("Имя*:"), firstNameEdit_);
    formLayout->addRow(QStringLiteral("Отчество:"), middleNameEdit_);
    formLayout->addRow(QStringLiteral("Email*:"), emailEdit_);
    formLayout->addRow(QStringLiteral("Адрес:"), addressEdit_);

    auto* dateLayout = new QHBoxLayout();
    yearSpin_ = new QSpinBox(this);
    yearSpin_->setRange(1900, 2100);
    yearSpin_->setValue(2000);
    monthSpin_ = new QSpinBox(this);
    monthSpin_->setRange(1, 12);
    monthSpin_->setValue(1);
    daySpin_ = new QSpinBox(this);
    daySpin_->setRange(1, 31);
    daySpin_->setValue(1);
    dateLayout->addWidget(yearSpin_);
    dateLayout->addWidget(monthSpin_);
    dateLayout->addWidget(daySpin_);
    formLayout->addRow(QStringLiteral("Дата рождения (Г/М/Д):"), dateLayout);

    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(new QLabel(QStringLiteral("Телефоны*:"), this));

    auto* phoneInputLayout = new QHBoxLayout();
    phoneTypeCombo_ = new QComboBox(this);
    phoneTypeCombo_->addItem(QStringLiteral("Рабочий"), static_cast<int>(PhoneType::Work));
    phoneTypeCombo_->addItem(QStringLiteral("Домашний"), static_cast<int>(PhoneType::Home));
    phoneTypeCombo_->addItem(QStringLiteral("Служебный"), static_cast<int>(PhoneType::Office));

    phoneValueEdit_ = new QLineEdit(this);
    phoneValueEdit_->setPlaceholderText(QStringLiteral("+7(812)123-45-67"));
    auto* addPhoneBtn = new QPushButton(QStringLiteral("Добавить"), this);
    phoneInputLayout->addWidget(phoneTypeCombo_);
    phoneInputLayout->addWidget(phoneValueEdit_, 1);
    phoneInputLayout->addWidget(addPhoneBtn);
    mainLayout->addLayout(phoneInputLayout);

    phonesList_ = new QListWidget(this);
    mainLayout->addWidget(phonesList_, 1);

    auto* removePhoneBtn = new QPushButton(QStringLiteral("Удалить выбранный телефон"), this);
    mainLayout->addWidget(removePhoneBtn);

    auto* buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    auto* okBtn = new QPushButton(QStringLiteral("Сохранить"), this);
    auto* cancelBtn = new QPushButton(QStringLiteral("Отмена"), this);
    buttonsLayout->addWidget(okBtn);
    buttonsLayout->addWidget(cancelBtn);
    mainLayout->addLayout(buttonsLayout);

    connect(addPhoneBtn, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(removePhoneBtn, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);
    connect(okBtn, &QPushButton::clicked, this, &ContactDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void ContactDialog::populateFromContact(const Contact& c) {
    lastNameEdit_->setText(QString::fromStdString(c.lastName()));
    firstNameEdit_->setText(QString::fromStdString(c.firstName()));
    middleNameEdit_->setText(QString::fromStdString(c.middleName()));
    emailEdit_->setText(QString::fromStdString(c.email()));
    addressEdit_->setText(QString::fromStdString(c.address()));
    yearSpin_->setValue(c.birthDate().year);
    monthSpin_->setValue(c.birthDate().month);
    daySpin_->setValue(c.birthDate().day);
    phones_ = c.phones();
    refreshPhonesList();
}

void ContactDialog::refreshPhonesList() {
    phonesList_->clear();
    for (std::size_t i = 0; i < phones_.size(); ++i) {
        const PhoneNumber& p = phones_[i];
        const QString line = QStringLiteral("%1: %2")
                                 .arg(QString::fromStdString(phoneTypeToString(p.type)),
                                      QString::fromStdString(p.value));
        phonesList_->addItem(line);
    }
}

void ContactDialog::onAddPhone() {
    const std::string rawNum = ContactValidator::trim(phoneValueEdit_->text().toStdString());
    if (rawNum.empty()) {
        QMessageBox::warning(this, QStringLiteral("Телефон"), QStringLiteral("Введите номер телефона."));
        return;
    }
    const int typeInt = phoneTypeCombo_->currentData().toInt();
    PhoneNumber entry;
    entry.type = static_cast<PhoneType>(typeInt);
    entry.value = rawNum;
    phones_.push_back(entry);
    phoneValueEdit_->clear();
    refreshPhonesList();
}

void ContactDialog::onRemovePhone() {
    const int row = phonesList_->currentRow();
    if (row < 0 || row >= static_cast<int>(phones_.size())) {
        return;
    }
    phones_.erase(phones_.begin() + row);
    refreshPhonesList();
}

void ContactDialog::onAccept() {
    Contact draft;
    if (hasExistingId_) {
        draft.setId(existingId_);
    }

    draft.setLastName(ContactValidator::trim(lastNameEdit_->text().toStdString()));
    draft.setFirstName(ContactValidator::trim(firstNameEdit_->text().toStdString()));
    draft.setMiddleName(ContactValidator::trim(middleNameEdit_->text().toStdString()));
    draft.setEmail(ContactValidator::removeAllSpaces(emailEdit_->text().toStdString()));
    draft.setAddress(ContactValidator::trim(addressEdit_->text().toStdString()));

    Date bd;
    bd.year = yearSpin_->value();
    bd.month = monthSpin_->value();
    bd.day = daySpin_->value();
    draft.setBirthDate(bd);
    draft.phones() = phones_;

    const ValidationResult res = ContactValidator::validateContact(draft);
    if (!res.valid) {
        QMessageBox::warning(this, QStringLiteral("Ошибка валидации"),
                             QString::fromStdString(res.error));
        return;
    }

    resultContact_ = draft;
    accept();
}

} // namespace phonebook::qtgui
