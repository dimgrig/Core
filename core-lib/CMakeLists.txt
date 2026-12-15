core_add_library(core-lib
    QT Core
    DEFINES CORE_LIB_LIBRARY
)

target_sources(core-lib PRIVATE
    Approximation.cpp
    CoreConfig.cpp
    IUserRoleManager.cpp
    Logger.cpp
    TestRunner.cpp
    enum_macro.cpp
    JsonValidator.cpp
    MockUserRoleManager.cpp
    Profiler.cpp
    Sleeper.cpp
    macroses.cpp
    mixins.cpp
    templates.cpp
    templates_cout.cpp

    Approximation.h
    CoreConfig.h    
    IUserRoleManager.h
    IUsersProvider.h
    Logger.h    
    MockUserRoleManager.h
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

