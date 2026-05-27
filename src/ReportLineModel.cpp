#include "ReportLineModel.h"

ReportLineModel::ReportLineModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ReportLineModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_filteredRows.size();
}

int ReportLineModel::count() const
{
    return m_filteredRows.size();
}

QVariant ReportLineModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_filteredRows.size()) {
        return {};
    }

    const ReportLineEntry &entry = m_entries.at(m_filteredRows.at(index.row()));
    switch (role) {
    case TextRole:
        return entry.text;
    case CategoryRole:
        return entry.category;
    default:
        return {};
    }
}

QHash<int, QByteArray> ReportLineModel::roleNames() const
{
    return {
        {TextRole, "text"},
        {CategoryRole, "category"},
    };
}

void ReportLineModel::setEntries(const QVector<ReportLineEntry> &entries)
{
    m_entries = entries;
    rebuildFilteredRows();
}

void ReportLineModel::setFilter(const QString &filter)
{
    const QString normalized = filter.isEmpty() ? QStringLiteral("all") : filter;
    if (m_filter == normalized) {
        return;
    }

    m_filter = normalized;
    rebuildFilteredRows();
}

void ReportLineModel::clear()
{
    m_entries.clear();
    rebuildFilteredRows();
}

void ReportLineModel::rebuildFilteredRows()
{
    beginResetModel();
    m_filteredRows.clear();

    for (int i = 0; i < m_entries.size(); ++i) {
        const QString &category = m_entries.at(i).category;
        if (m_filter == QStringLiteral("all")
            || (m_filter == QStringLiteral("crash")
                && (category == QStringLiteral("crash") || category == QStringLiteral("resolved")))
            || (m_filter == QStringLiteral("missing") && category == QStringLiteral("missing"))
            || (m_filter == QStringLiteral("resolved") && category == QStringLiteral("resolved"))) {
            m_filteredRows.append(i);
        }
    }

    endResetModel();
    emit countChanged();
}
