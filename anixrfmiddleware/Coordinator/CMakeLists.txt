cmake_minimum_required(VERSION 3.19)
project(Coordinator LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core WebSockets)

qt_standard_project_setup()

qt_add_executable(Coordinator
    main.cpp
    coordinatorprocess.cpp
    xrfapi_params/LoginParams.cpp
)

target_link_libraries(Coordinator
    PRIVATE
        Qt::Core
        Qt::WebSockets
        Common
)

install(TARGETS Coordinator
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

add_subdirectory(test/CoordinatorTest)
