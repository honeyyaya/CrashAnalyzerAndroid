#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

struct MissingModuleEntry {
    QString name;
    QString detail;
    QString category;
};

class MissingModuleModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        DetailRole,
        CategoryRole,
    };

    explicit MissingModuleModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int count() const;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setModules(const QVector<MissingModuleEntry> &modules);
    void clear();

signals:
    void countChanged();

private:
    QVector<MissingModuleEntry> m_modules;
};
