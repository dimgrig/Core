set(_journal_qt Core)
if(NOT EMSCRIPTEN)
    list(APPEND _journal_qt Sql)
endif()

core_add_library(core-journal-lib
    QT ${_journal_qt}
    DEPENDS core-lib
)

if(NOT EMSCRIPTEN)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Sql)
    target_link_libraries(core-journal-lib PUBLIC Qt${QT_VERSION_MAJOR}::Sql)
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

