core_add_library(core-lib
    QT Core
    DEFINES CORELIB_LIBRARY
)

target_sources(core-lib PRIVATE
    Approximation.cpp
    CoreConfig.cpp
    Logger.cpp
    TestRunner.cpp
    enum_macro.cpp
    JsonValidator.cpp
    mixins.cpp
    Profiler.cpp
    Sleeper.cpp
    macroses.cpp
    templates.cpp
    templates_cout.cpp

    Approximation.h
    CoreConfig.h
    Logger.h
    Random.h
    TestRunner.h
    enum_macro.h
    mixins.h
    Profiler.h
    Sleeper.h
    bit.h
    interfaces.h
    JsonValidator.h
    macroses.h
    templates.h
    templates_cout.h
    visitor.h
    core-lib-global.h
)

