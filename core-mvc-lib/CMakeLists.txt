option(CORE_ENABLE_PRINTSUPPORT "Enable printer support (QPrintDialog/QPrinter)" OFF)

set(_mvc_qt Core Gui Widgets Sql)
if(CORE_ENABLE_PRINTSUPPORT)
    list(APPEND _mvc_qt PrintSupport)
endif()

core_add_library(core-mvc-lib
    QT ${_mvc_qt}
    DEPENDS core-lib core-journal-lib core-widgets-lib
)

target_sources(core-mvc-lib PRIVATE
    BaseEditTableModel.cpp
    BaseEditTableView.cpp
    BaseSqlRelationalTableModel.cpp
    BaseTableModel.cpp
    BaseTableView.cpp
    BaseVirtualTableModel.cpp
    CleanupManager.cpp
    Completer.cpp
    DateDelegate.cpp
    DateTimeUTCDelegate.cpp
    DoubleSpinBoxDelegate.cpp
    EditBar.cpp
    EnumFilterWidget.cpp
    FilterHeader.cpp
    JournalCategoriesTableModel.cpp
    JournalController.cpp
    JournalTableModel.cpp
    JournalTableView.cpp
    JsonEditorWidget.cpp
    JsonItemDelegate.cpp
    JsonTableModel.cpp
    JsonValidator.cpp
    LineEditDelegate.cpp
    ListEditDelegate.cpp
    LogLevelDelegate.cpp
    LookupDelegate.cpp
    ModbusRegTableView.cpp
    ModbusRegistersWidget.cpp
    NumericFilterWidget.cpp
    NumericIdProxyModel.cpp
    ReadOnlyDelegate.cpp
    SpinBoxDelegate.cpp
    StringIdProxyModel.cpp
    TableShortcutHandler.cpp
    TemplateEditRelationalTableModel.cpp
    TemplateEditTableModel.cpp
    UniversalFormWidget.cpp
    ValueListDelegate.cpp

    BaseEditTableModel.h
    BaseEditTableView.h
    BaseSqlRelationalTableModel.h
    BaseTableModel.h
    BaseTableView.h
    BaseVirtualTableModel.h
    CleanupManager.h
    Completer.h
    DateDelegate.h
    DateTimeUTCDelegate.h
    DoubleSpinBoxDelegate.h
    EditBar.h
    EnumFilterWidget.h
    FilterHeader.h
    JournalCategoriesTableModel.h
    JournalController.h
    JournalTableModel.h
    JournalTableView.h
    JsonEditorWidget.h
    JsonItemDelegate.h
    JsonTableModel.h
    JsonValidator.h
    LineEditDelegate.h
    ListEditDelegate.h
    LogLevelDelegate.h
    LookupDelegate.h
    ModbusRegTableView.h
    ModbusRegistersWidget.h
    NumericFilterWidget.h
    NumericIdProxyModel.h
    ReadOnlyDelegate.h
    SpinBoxDelegate.h
    StringIdProxyModel.h
    TableShortcutHandler.h
    TemplateEditRelationalTableModel.h
    TemplateEditRelationalTableModel.hpp
    TemplateEditTableModel.h
    TemplateEditTableModel.hpp
    UniversalFormWidget.h
    ValueListDelegate.h
    core-mvc-lib-global.h
)
