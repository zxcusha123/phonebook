#include "phonebook/qt/MainWindow.h"
#include "phonebook/ContactSearch.h"
#include "phonebook/qt/ContactDialog.h"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

namespace phonebook::qtgui {

MainWindow::MainWindow(IContactStorage& storage, QWidget* parent)
    : QMainWindow(parent), storage_(storage) {
    buildUi();
    setWindowTitle(QStringLiteral("Телефонный справочник (Qt + PostgreSQL)"));
    resize(960, 560);
    onReload();
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    auto* filterLayout = new QHBoxLayout();

    searchLastName_ = new QLineEdit(this);
    searchLastName_->setPlaceholderText(QStringLiteral("Фамилия..."));
    searchFirstName_ = new QLineEdit(this);
    searchFirstName_->setPlaceholderText(QStringLiteral("Имя..."));
    searchEmail_ = new QLineEdit(this);
    searchEmail_->setPlaceholderText(QStringLiteral("Email..."));
    searchPhone_ = new QLineEdit(this);
    searchPhone_->setPlaceholderText(QStringLiteral("Телефон..."));
    auto* clearFilterBtn = new QPushButton(QStringLiteral("Сброс"), this);

    filterLayout->addWidget(searchLastName_);
    filterLayout->addWidget(searchFirstName_);
    filterLayout->addWidget(searchEmail_);
    filterLayout->addWidget(searchPhone_);
    filterLayout->addWidget(clearFilterBtn);
    layout->addLayout(filterLayout);

    model_ = new ContactTableModel(this);
    tableView_ = new QTableView(this);
    tableView_->setModel(model_);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView_->setSortingEnabled(true);
    tableView_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(tableView_, 1);

    auto* actionsLayout = new QHBoxLayout();
    auto* addBtn = new QPushButton(QStringLiteral("Добавить"), this);
    auto* editBtn = new QPushButton(QStringLiteral("Редактировать"), this);
    auto* delBtn = new QPushButton(QStringLiteral("Удалить"), this);
    auto* reloadBtn = new QPushButton(QStringLiteral("Обновить"), this);
    actionsLayout->addWidget(addBtn);
    actionsLayout->addWidget(editBtn);
    actionsLayout->addWidget(delBtn);
    actionsLayout->addStretch();
    actionsLayout->addWidget(reloadBtn);
    layout->addLayout(actionsLayout);
    setCentralWidget(central);

    connect(searchLastName_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(searchFirstName_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(searchEmail_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(searchPhone_, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(clearFilterBtn, &QPushButton::clicked, this, [this]() {
        searchLastName_->clear();
        searchFirstName_->clear();
        searchEmail_->clear();
        searchPhone_->clear();
    });
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(reloadBtn, &QPushButton::clicked, this, &MainWindow::onReload);
    connect(tableView_, &QTableView::doubleClicked, this, &MainWindow::onEditContact);
}

void MainWindow::onReload() {
    allContacts_ = storage_.all();
    applyFilter();
}

void MainWindow::onFilterChanged() {
    applyFilter();
}

void MainWindow::applyFilter() {
    ContactQuery q;
    q.lastName = searchLastName_->text().toStdString();
    q.firstName = searchFirstName_->text().toStdString();
    q.email = searchEmail_->text().toStdString();
    q.phone = searchPhone_->text().toStdString();
    const std::vector<Contact> filtered = ContactSearch::search(allContacts_, q);
    model_->setContacts(filtered);
}

const Contact* MainWindow::selectedContact() const {
    const QModelIndex idx = tableView_->currentIndex();
    if (!idx.isValid()) {
        return nullptr;
    }
    return model_->contactAt(idx.row());
}

void MainWindow::onAddContact() {
    ContactDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    if (!storage_.add(dlg.contact())) {
        QMessageBox::critical(this, QStringLiteral("Ошибка сохранения"),
                              QStringLiteral("Не удалось сохранить контакт в хранилище."));
        return;
    }
    onReload();
}

void MainWindow::onEditContact() {
    const Contact* sel = selectedContact();
    if (sel == nullptr) {
        QMessageBox::information(this, QStringLiteral("Редактирование"),
                                 QStringLiteral("Выберите контакт в таблице."));
        return;
    }
    ContactDialog dlg(*sel, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    if (!storage_.update(dlg.contact())) {
        QMessageBox::critical(this, QStringLiteral("Ошибка обновления"),
                              QStringLiteral("Не удалось обновить контакт в хранилище."));
        return;
    }
    onReload();
}

void MainWindow::onDeleteContact() {
    const Contact* sel = selectedContact();
    if (sel == nullptr) {
        QMessageBox::information(this, QStringLiteral("Удаление"),
                                 QStringLiteral("Выберите контакт в таблице."));
        return;
    }
    const QMessageBox::StandardButton reply = QMessageBox::question(
        this, QStringLiteral("Подтверждение"),
        QStringLiteral("Удалить контакт #%1?").arg(sel->id()),
        QMessageBox::Yes | QMessageBox::No);
    if (reply != QMessageBox::Yes) {
        return;
    }
    if (!storage_.remove(sel->id())) {
        QMessageBox::critical(this, QStringLiteral("Ошибка удаления"),
                              QStringLiteral("Не удалось удалить контакт из хранилища."));
        return;
    }
    onReload();
}

} // namespace phonebook::qtgui
