#include "JournalCategoriesTableModel.h"

JournalCategoriesTableModel::JournalCategoriesTableModel(QObject* parent)
    : BaseVirtualTableModel(parent)
{
    m_isEditable = false;
}

QStringList JournalCategoriesTableModel::columnHeaders() const
{
    return { QStringLiteral("ID"), QStringLiteral("Категория") };
}

int JournalCategoriesTableModel::entityCount() const
{
    return static_cast<int>(m_categories.size());
}

QVariant JournalCategoriesTableModel::realData(int row, int realColumn, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();
    if (row < 0 || row >= static_cast<int>(m_categories.size()))
        return QVariant();

    const auto& cat = m_categories.at(row);
    switch (realColumn) {
    case CategoryIdColumn:   return cat.id;
    case CategoryNameColumn: return cat.name;
    default:                 return QVariant();
    }
}

QVariant JournalCategoriesTableModel::virtualData(int row, int virtualColumn, int role) const
{
    Q_UNUSED(row);
    Q_UNUSED(virtualColumn);
    Q_UNUSED(role);
    return QVariant();
}

void JournalCategoriesTableModel::setCategories(const QList<JournalCategoryDTO>& categories)
{
    beginResetModel();
    m_categories = categories;
    QList<int> ids;
    ids.reserve(static_cast<int>(m_categories.size()));
    for (const auto& c : m_categories) {
        ids.append(c.id);
    }
    rebuildIdIndex(ids);
    endResetModel();
}

int JournalCategoriesTableModel::findRowByCategoryId(int categoryId) const
{
    return findRowById(categoryId);
}

QString JournalCategoriesTableModel::categoryNameById(int categoryId) const
{
    const int row = findRowById(categoryId);
    if (row < 0 || row >= static_cast<int>(m_categories.size()))
        return QString();
    return m_categories.at(row).name;
}
