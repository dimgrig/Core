#ifndef JOURNALCONTROLLER_H
#define JOURNALCONTROLLER_H

#include <QObject>
#include <QList>
#include <QMap>

#include <core-journal-lib/JournalTypes.h>
#include <core-mvc-lib/JournalCategoriesTableModel.h>

#include "core-mvc-lib-global.h"

class JournalDataSource;
class JournalTableModel;

class CORE_MVC_LIB_EXPORT JournalController : public QObject {
    Q_OBJECT
public:
    explicit JournalController(JournalDataSource* source,
                               JournalTableModel* model,
                               QObject* parent = nullptr);

    void setPageSize(int limit);
    int  pageSize()    const { return m_limit; }
    int  loadedCount() const { return m_loaded; }
    int  totalCount()  const { return m_total; }
    bool isLoading()   const { return m_loading; }

    const JournalFilter& filter() const { return m_filter; }
    const QList<JournalCategoryDTO>& categories() const { return m_categories; }
    void refreshCategories();

public slots:
    /// Сбросить модель и загрузить первую страницу.
    void start();
    /// Загрузить следующую страницу (подключается к moreDataRequested).
    void loadNextPage();
    /// Обработчик изменений фильтра из FilterHeader (section == -1 сбрасывает всё).
    void onHeaderFilterChanged(int section, const QString& text);

private slots:
    void onJournalReceived(const QList<JournalEntryDTO>& entries, int total);
    void onCategoriesReceived(const QList<JournalCategoryDTO>& categories);
    void onJournalEntryPushed(const JournalEntryDTO& entry);
    void onSourceError(const QString& error);
    void onSourceConnected();

private:
    JournalDataSource* m_source = nullptr;
    JournalTableModel* m_model  = nullptr;

    int  m_limit        = 100;
    int  m_loaded       = 0;
    int  m_total        = -1;
    bool m_loading      = false;
    bool m_started      = false;
    bool m_initialLoad  = false;

    QMap<int, QString> m_rawFilters;
    JournalFilter m_filter;
    QList<JournalCategoryDTO> m_categories;
    JournalCategoriesTableModel* m_categoriesModel = nullptr;
};

#endif // JOURNALCONTROLLER_H
