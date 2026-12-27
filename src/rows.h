#pragma once
#include <QAbstractListModel>
#include <QVariantList>

// Keep the existing QVariantList playback API while notifying views only
// about inserted pages. Qt's implicit sharing keeps snapshots inexpensive.
class Rows : public QAbstractListModel
{
public:
    explicit Rows(const QVariantList &source) : m_source(source) {}
    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : m_count;
    }
    QVariant data(const QModelIndex &index, int role) const override
    {
        if (role != Qt::UserRole || !index.isValid() || index.row() >= m_count)
            return {};
        return m_source.value(index.row());
    }
    QHash<int, QByteArray> roleNames() const override
    {
        return {{Qt::UserRole, "rowData"}};
    }
    void reset()
    {
        beginResetModel();
        m_count = m_source.size();
        endResetModel();
    }
    void grow()
    {
        if (m_count >= m_source.size()) {
            reset();
            return;
        }
        beginInsertRows({}, m_count, m_source.size() - 1);
        m_count = m_source.size();
        endInsertRows();
    }
private:
    const QVariantList &m_source;
    int m_count = 0;
};
