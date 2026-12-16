#pragma once

#include "phonebook/Contact.h"
#include "phonebook/ContactSort.h"
#include <QAbstractTableModel>
#include <vector>

namespace phonebook::qtgui {

class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        ColId = 0,
        ColLastName,
        ColFirstName,
        ColMiddleName,
        ColEmail,
        ColPhones,
        ColBirthDate,
        ColAddress,
        ColCount
    };

    explicit ContactTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    void setContacts(const std::vector<Contact>& contacts);
    const Contact* contactAt(int row) const;
    void applyCurrentSort();

private:
    std::vector<Contact> contacts_;
    int sortColumn_ = ColLastName;
    Qt::SortOrder sortOrder_ = Qt::AscendingOrder;
};

} // namespace phonebook::qtgui
