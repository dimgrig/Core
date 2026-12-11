#include "JournalController.h"
#include "JournalDataSource.h"
#include "JournalTableModel.h"

#include <core-lib/CoreConfig.h>
#include <core-lib/Logger.h>

JournalController::JournalController(JournalDataSource* source,
                                     JournalTableModel* model,
                                     QObject* parent)
    : QObject(parent)
    , m_source(source)
    , m_model(model)
{
    Q_ASSERT(m_model);

    connect(m_model, &JournalTableModel::moreDataRequested,
            this, &JournalController::loadNextPage);

    connect(m_model, &JournalTableModel::exportAllRequested,
            this, [this](JournalDataSource::ExportCallback callback) {
                if (m_source) {
                    m_source->fetchAllForExport(m_filter, std::move(callback));
                } else if (callback) {
                    callback({}, QStringLiteral("DataSource is null"));
                }
            });

    if (m_source) {
        connect(m_source, &JournalDataSource::entriesReceived,
                this, &JournalController::onJournalReceived);
        connect(m_source, &JournalDataSource::categoriesReceived,
                this, &JournalController::onCategoriesReceived);
        connect(m_source, &JournalDataSource::entryPushed,
                this, &JournalController::onJournalEntryPushed);
        connect(m_source, &JournalDataSource::errorOccurred,
                this, &JournalController::onSourceError);
        connect(m_source, &JournalDataSource::connected,
                this, &JournalController::onSourceConnected);
    }
}

void JournalController::setPageSize(int limit) {
    m_limit = qBound(1, limit, 1000);
}

void JournalController::refreshCategories() {
    if (m_source) {
        m_source->fetchCategories();
    }
}

void JournalController::start()
{
    m_started     = true;
    m_initialLoad = true;
    m_loaded      = 0;
    m_total       = -1;
    m_loading     = true;

    m_model->setHasMore(true);
    m_model->setFetching(false);
    m_model->clearEntries();

    if (!m_source) {
        m_loading     = false;
        m_initialLoad = false;
        m_model->setHasMore(false);
        return;
    }

    m_model->setFetching(true);
    m_source->fetchJournal(m_limit, 0, m_filter);
}


void JournalController::loadNextPage() {
    if (!m_source || !m_model || m_loading) return;
    if (m_total >= 0 && m_loaded >= m_total) {
        m_model->setHasMore(false);
        return;
    }

    m_loading = true;
    m_model->setFetching(true);
    m_source->fetchJournal(m_limit, m_loaded, m_filter);
}

void JournalController::onHeaderFilterChanged(int section, const QString& text) {
    if (section == -1) {
        m_rawFilters.clear();
    } else if (text.isEmpty()) {
        m_rawFilters.remove(section);
    } else {
        m_rawFilters[section] = text;
    }

    m_filter = fromHeaderFilters(
        m_rawFilters,
        JournalTimestampColumn,
        JournalLevelColumn,
        JournalCategoryColumn,
        JournalMessageColumn,
        DATE_TIME_FORMAT_WITHOUT_MS);

    start();
}


void JournalController::onJournalReceived(
    const QList<JournalEntryDTO>& entries, int total)
{
    m_loading     = false;
    m_initialLoad = false;
    m_model->setFetching(false);
    m_total = total;

    int added = 0;
    if (!entries.isEmpty()) {
        added = m_model->appendEntries(entries);
        m_loaded += added;
    }

    const bool hasMore = !entries.isEmpty()
                         && (m_total < 0 || m_loaded < m_total);
    m_model->setHasMore(hasMore);
}

void JournalController::onCategoriesReceived(const QList<JournalCategoryDTO>& categories)
{
    m_categories = categories;
    if (m_categoriesModel) {
        m_categoriesModel->setCategories(categories);
    }
}

void JournalController::onJournalEntryPushed(const JournalEntryDTO& entry)
{
    // Пока идёт первичная загрузка первой страницы с сервера, не вставляем push-события
    // до получения ответа — они либо уже в выборке, либо вставятся после неё в правильном порядке
    if (m_initialLoad) {
        return;
    }

    if (!m_filter.matches(entry)) {
        return;
    }

    if (m_model->findRowByEntryId(entry.id) >= 0) {
        return;
    }

    m_model->prependEntries({entry});
    m_loaded++;
    if (m_total >= 0) {
        m_total++;
    }
}

void JournalController::onSourceError(const QString& error) {
    Q_UNUSED(error);
    if (!m_loading) return;
    m_loading = false;
    m_model->setFetching(false);
    m_model->setHasMore(false);
}

void JournalController::onSourceConnected() {
    if (!m_started) return;
    start();
}
