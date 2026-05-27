#include "MissingModuleModel.h"

MissingModuleModel::MissingModuleModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MissingModuleModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_modules.size();
}

int MissingModuleModel::count() const
{
    return m_modules.size();
}

QVariant MissingModuleModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_modules.size()) {
        return {};
    }

    const MissingModuleEntry &entry = m_modules.at(index.row());
    switch (role) {
    case NameRole:
        return entry.name;
    case DetailRole:
        return entry.detail;
    case CategoryRole:
        return entry.category;
    default:
        return {};
    }
}

QHash<int, QByteArray> MissingModuleModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {DetailRole, "detail"},
        {CategoryRole, "category"},
    };
}

void MissingModuleModel::setModules(const QVector<MissingModuleEntry> &modules)
{
    beginResetModel();
    m_modules = modules;
    endResetModel();
    emit countChanged();
}

void MissingModuleModel::clear()
{
    beginResetModel();
    m_modules.clear();
    endResetModel();
    emit countChanged();
}
