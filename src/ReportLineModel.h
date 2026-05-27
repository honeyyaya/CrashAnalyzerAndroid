#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

struct ReportLineEntry {
    QString text;
    QString category;
};

class ReportLineModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        TextRole = Qt::UserRole + 1,
        CategoryRole,
    };

    explicit ReportLineModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int count() const;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setEntries(const QVector<ReportLineEntry> &entries);
    void setFilter(const QString &filter);
    void clear();

signals:
    void countChanged();

private:
    void rebuildFilteredRows();

    QVector<ReportLineEntry> m_entries;
    QVector<int> m_filteredRows;
    QString m_filter = QStringLiteral("all");
};
