cmake_minimum_required(VERSION 3.19)
project(XrfMiddlewareProcessTest LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core WebSockets)

qt_standard_project_setup()

qt_add_executable(XrfMiddlewareProcessTest
    main.cpp
)

target_link_libraries(XrfMiddlewareProcessTest
    PRIVATE
        Qt6::Core
        Qt6::WebSockets
        Common
)

install(TARGETS XrfMiddlewareProcessTest
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
