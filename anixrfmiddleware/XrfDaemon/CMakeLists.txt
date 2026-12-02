cmake_minimum_required(VERSION 3.19)
project(XrfDaemon LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core WebSockets)

qt_standard_project_setup()

qt_add_executable(XrfDaemon
    main.cpp
    xrfdaemonprocess.cpp
)

target_link_libraries(XrfDaemon
    PRIVATE
        Qt::Core
        Qt::WebSockets
        Common
)

install(TARGETS XrfDaemon
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

