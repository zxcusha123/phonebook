#pragma once

#include "phonebook/Contact.h"
#include "phonebook/PhoneNumber.h"
#include <QDialog>
#include <vector>

class QComboBox;
class QLineEdit;
class QListWidget;
class QSpinBox;

namespace phonebook::qtgui {

class ContactDialog : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget* parent = nullptr);
    explicit ContactDialog(const Contact& existing, QWidget* parent = nullptr);

    Contact contact() const { return resultContact_; }

private slots:
    void onAddPhone();
    void onRemovePhone();
    void onAccept();

private:
    void buildUi();
    void populateFromContact(const Contact& c);
    void refreshPhonesList();

    bool hasExistingId_ = false;
    Contact::Id existingId_ = 0;
    Contact resultContact_;

    std::vector<PhoneNumber> phones_;

    QLineEdit* lastNameEdit_ = nullptr;
    QLineEdit* firstNameEdit_ = nullptr;
    QLineEdit* middleNameEdit_ = nullptr;
    QLineEdit* emailEdit_ = nullptr;
    QLineEdit* addressEdit_ = nullptr;

    QSpinBox* yearSpin_ = nullptr;
    QSpinBox* monthSpin_ = nullptr;
    QSpinBox* daySpin_ = nullptr;

    QComboBox* phoneTypeCombo_ = nullptr;
    QLineEdit* phoneValueEdit_ = nullptr;
    QListWidget* phonesList_ = nullptr;
};

} // namespace phonebook::qtgui
