#pragma once

#include "phonebook/Contact.h"
#include "phonebook/ContactStorage.h"
#include "phonebook/qt/ContactTableModel.h"
#include <QMainWindow>
#include <vector>

class QLineEdit;
class QTableView;

namespace phonebook::qtgui {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(IContactStorage& storage, QWidget* parent = nullptr);

private slots:
    void onReload();
    void onFilterChanged();
    void onAddContact();
    void onEditContact();
    void onDeleteContact();

private:
    void buildUi();
    void applyFilter();
    const Contact* selectedContact() const;

    IContactStorage& storage_;
    std::vector<Contact> allContacts_;

    ContactTableModel* model_ = nullptr;
    QTableView* tableView_ = nullptr;

    QLineEdit* searchLastName_ = nullptr;
    QLineEdit* searchFirstName_ = nullptr;
    QLineEdit* searchEmail_ = nullptr;
    QLineEdit* searchPhone_ = nullptr;
};

} // namespace phonebook::qtgui
