#ifndef JOURNALTABLEVIEW_H
#define JOURNALTABLEVIEW_H

#include <core-mvc-lib/BaseEditTableView.h>
#include <core-journal-lib/JournalTypes.h>

#include "core-mvc-lib-global.h"

class CORE_MVC_LIB_EXPORT JournalTableView : public BaseEditTableView {
    Q_OBJECT
public:
    explicit JournalTableView(QWidget *parent = nullptr);
    ~JournalTableView() override;

    TableType get_table_type() override { return TableType_Journal; }
    void set_table_title() override { this->_table_title = "Журнал"; }
    void set_table_subtitle() override { this->_table_subtitle = ""; }

protected:
    bool showEditActionsInContextMenu() const override { return false; }
    bool showExportInContextMenu() const override { return true; }
    bool canShowColumn(int col) const override { return col != JournalIdColumn; }
public slots:
    void slot_export_csv() override;
};

#endif // JOURNALTABLEVIEW_H
