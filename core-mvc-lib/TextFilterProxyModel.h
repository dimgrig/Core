#ifndef CORE_TEXT_FILTER_PROXY_MODEL_H
#define CORE_TEXT_FILTER_PROXY_MODEL_H

#include <QList>
#include <QSortFilterProxyModel>
#include <QString>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT TextFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    /// filterColumn = -1 означает поиск по всем колонкам (или по списку filterColumns)
    explicit TextFilterProxyModel(int filterColumn = -1, QObject* parent = nullptr);
    ~TextFilterProxyModel() override = default;

    void setFilterColumn(int column);
    int  filterColumn() const { return m_filterColumn; }

    void setFilterColumns(const QList<int>& columns);
    QList<int> filterColumns() const { return m_filterColumns; }

    void setCaseSensitivity(Qt::CaseSensitivity cs);
    Qt::CaseSensitivity caseSensitivity() const { return m_caseSensitivity; }

    QString filterText() const { return m_filterText; }

public slots:
    void setFilterText(const QString& text);
    void clearFilter();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    int                 m_filterColumn = -1;
    QList<int>          m_filterColumns;
    QString             m_filterText;
    Qt::CaseSensitivity m_caseSensitivity = Qt::CaseInsensitive;
};

#endif // CORE_TEXT_FILTER_PROXY_MODEL_H
