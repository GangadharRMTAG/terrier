cmake_minimum_required(VERSION 3.19)
project(ResultManager LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core WebSockets)

qt_standard_project_setup()

qt_add_executable(ResultManager
    main.cpp
    resultmanagerprocess.cpp
)

target_link_libraries(ResultManager
    PRIVATE
        Qt::Core
        Qt::WebSockets
        Common
)

install(TARGETS ResultManager
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
