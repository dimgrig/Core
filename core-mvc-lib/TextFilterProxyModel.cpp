#include "TextFilterProxyModel.h"

TextFilterProxyModel::TextFilterProxyModel(int filterColumn, QObject* parent)
    : QSortFilterProxyModel(parent)
    , m_filterColumn(filterColumn)
{
    setDynamicSortFilter(true);
}

void TextFilterProxyModel::setFilterColumn(int column)
{
    if (m_filterColumn == column && m_filterColumns.isEmpty())
        return;

    m_filterColumn = column;
    m_filterColumns.clear();
    invalidateFilter();
}

void TextFilterProxyModel::setFilterColumns(const QList<int>& columns)
{
    if (m_filterColumns == columns)
        return;

    m_filterColumns = columns;
    m_filterColumn = -1;
    invalidateFilter();
}

void TextFilterProxyModel::setCaseSensitivity(Qt::CaseSensitivity cs)
{
    if (m_caseSensitivity == cs)
        return;

    m_caseSensitivity = cs;
    if (!m_filterText.isEmpty()) {
        invalidateFilter();
    }
}

void TextFilterProxyModel::setFilterText(const QString& text)
{
    if (m_filterText == text)
        return;

    m_filterText = text;
    invalidateFilter();
}

void TextFilterProxyModel::clearFilter()
{
    setFilterText(QString());
}

bool TextFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (m_filterText.isEmpty())
        return true;

    const auto* src = sourceModel();
    if (!src)
        return false;

    const int colCount = src->columnCount(sourceParent);

    auto matchesColumn = [&](int col) -> bool {
        if (col < 0 || col >= colCount)
            return false;
        const QModelIndex idx = src->index(sourceRow, col, sourceParent);
        const QString cellText = src->data(idx, filterRole()).toString();
        return cellText.contains(m_filterText, m_caseSensitivity);
    };

    if (!m_filterColumns.isEmpty()) {
        for (int col : m_filterColumns) {
            if (matchesColumn(col))
                return true;
        }
        return false;
    }

    if (m_filterColumn >= 0) {
        return matchesColumn(m_filterColumn);
    }

    for (int col = 0; col < colCount; ++col) {
        if (matchesColumn(col))
            return true;
    }
    return false;
}
