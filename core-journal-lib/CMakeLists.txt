set(_journal_qt Core)
if(NOT EMSCRIPTEN)
    list(APPEND _journal_qt Sql)
endif()

core_add_library(core-journal-lib
    QT ${_journal_qt}
    DEPENDS core-lib
)

if(NOT EMSCRIPTEN)
    target_sources(core-journal-lib PRIVATE
        Journal.cpp
        LocalJournalDataSource.cpp

        Journal.h
        LocalJournalDataSource.h
    )
endif()

target_sources(core-journal-lib PRIVATE
    JournalAccess.cpp
    JournalBase.cpp
    JournalDataSource.cpp

    Categories.h
    JournalAccess.h
    JournalBase.h
    JournalDataSource.h
    JournalTypes.h
    core-journal-lib-global.h
)
