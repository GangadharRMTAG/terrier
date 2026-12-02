cmake_minimum_required(VERSION 3.19)
project(SettingsManager LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core WebSockets)

qt_standard_project_setup()

qt_add_executable(SettingsManager
    main.cpp
    settingsmanagerprocess.cpp
)

qt_add_resources(SettingsManager "settings"
    PREFIX "/settings"
    BASE "settings"
    FILES
        settings/global/factory.json
)

target_link_libraries(SettingsManager
    PRIVATE
        Qt::Core
        Qt::WebSockets
        Common
)

install(TARGETS SettingsManager
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

add_subdirectory(test/SettingsManagerLoadTest)
