#include "phonebook/qt/ContactTableModel.h"
#include <QStringList>

namespace phonebook::qtgui {

namespace {

QString formatPhones(const Contact& c) {
    QStringList parts;
    for (std::size_t i = 0; i < c.phones().size(); ++i) {
        const PhoneNumber& p = c.phones()[i];
        const QString typeStr = QString::fromStdString(phoneTypeToString(p.type));
        const QString valStr = QString::fromStdString(p.value);
        parts.append(QString("[%1: %2]").arg(typeStr, valStr));
    }
    return parts.join(", ");
}

QString formatBirthDate(const Date& d) {
    return QString("%1-%2-%3")
        .arg(d.year, 4, 10, QChar('0'))
        .arg(d.month, 2, 10, QChar('0'))
        .arg(d.day, 2, 10, QChar('0'));
}

} // namespace

ContactTableModel::ContactTableModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(contacts_.size());
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return ColCount;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(contacts_.size())) {
        return {};
    }
    if (role != Qt::DisplayRole) {
        return {};
    }

    const Contact& c = contacts_[static_cast<std::size_t>(index.row())];
    switch (index.column()) {
        case ColId:
            return c.id();
        case ColLastName:
            return QString::fromStdString(c.lastName());
        case ColFirstName:
            return QString::fromStdString(c.firstName());
        case ColMiddleName:
            return QString::fromStdString(c.middleName());
        case ColEmail:
            return QString::fromStdString(c.email());
        case ColPhones:
            return formatPhones(c);
        case ColBirthDate:
            return formatBirthDate(c.birthDate());
        case ColAddress:
            return QString::fromStdString(c.address());
        default:
            return {};
    }
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }
    switch (section) {
        case ColId:
            return QStringLiteral("ID");
        case ColLastName:
            return QStringLiteral("Фамилия");
        case ColFirstName:
            return QStringLiteral("Имя");
        case ColMiddleName:
            return QStringLiteral("Отчество");
        case ColEmail:
            return QStringLiteral("Email");
        case ColPhones:
            return QStringLiteral("Телефоны");
        case ColBirthDate:
            return QStringLiteral("Дата рождения");
        case ColAddress:
            return QStringLiteral("Адрес");
        default:
            return {};
    }
}

void ContactTableModel::sort(int column, Qt::SortOrder order) {
    sortColumn_ = column;
    sortOrder_ = order;
    applyCurrentSort();
}

void ContactTableModel::setContacts(const std::vector<Contact>& contacts) {
    beginResetModel();
    contacts_ = contacts;
    endResetModel();
    applyCurrentSort();
}

const Contact* ContactTableModel::contactAt(int row) const {
    if (row < 0 || row >= static_cast<int>(contacts_.size())) {
        return nullptr;
    }
    return &contacts_[static_cast<std::size_t>(row)];
}

void ContactTableModel::applyCurrentSort() {
    SortField field = SortField::LastName;
    bool sortable = true;
    switch (sortColumn_) {
        case ColLastName:
            field = SortField::LastName;
            break;
        case ColFirstName:
            field = SortField::FirstName;
            break;
        case ColMiddleName:
            field = SortField::MiddleName;
            break;
        case ColEmail:
            field = SortField::Email;
            break;
        case ColBirthDate:
            field = SortField::BirthDate;
            break;
        default:
            sortable = false;
            break;
    }

    if (!sortable || contacts_.size() < 2) {
        return;
    }

    const SortOrder order = (sortOrder_ == Qt::DescendingOrder) ? SortOrder::Desc : SortOrder::Asc;
    beginResetModel();
    ContactSort::sort(contacts_, field, order);
    endResetModel();
}

} // namespace phonebook::qtgui
