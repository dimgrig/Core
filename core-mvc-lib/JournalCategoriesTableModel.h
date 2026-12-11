#ifndef CORE_JOURNAL_CATEGORIES_TABLE_MODEL_H
#define CORE_JOURNAL_CATEGORIES_TABLE_MODEL_H

#include <QList>
#include <QStringList>
#include <QVariant>

#include <core-journal-lib/JournalTypes.h>
#include "BaseVirtualTableModel.h"
#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT JournalCategoriesTableModel : public BaseVirtualTableModel {
    Q_OBJECT
public:
    explicit JournalCategoriesTableModel(QObject* parent = nullptr);
    ~JournalCategoriesTableModel() override = default;

    enum JournalCategoriesColumns {
        CategoryIdColumn = 0,
        CategoryNameColumn,
        CategoryColumnCount
    };

    enum JournalCategoriesVirtualColumns {
        JournalCategoriesVirtualColumnCount = 0
    };

    // ── Контракт BaseVirtualTableModel ──
    int         baseColumnCount()    const override { return CategoryColumnCount; }
    int         virtualColumnCount() const override { return JournalCategoriesVirtualColumnCount; }
    QStringList columnHeaders()      const override;
    int         entityCount()        const override;
    QVariant    realData(int row, int realColumn, int role) const override;
    QVariant    virtualData(int row, int virtualColumn, int role) const override;

    // ── Данные ──
    void setCategories(const QList<JournalCategoryDTO>& categories);
    const QList<JournalCategoryDTO>& categories() const { return m_categories; }
    int  findRowByCategoryId(int categoryId) const;
    QString categoryNameById(int categoryId) const;

private:
    QList<JournalCategoryDTO> m_categories;
};

#endif // CORE_JOURNAL_CATEGORIES_TABLE_MODEL_H
