# @file test/MiddlewareClientTest/CMakeLists.txt
# @brief Builds the QTest suite for the MiddlewareClient WebSocket transport.

qt_add_executable(MiddlewareClientTest
    tst_middlewareclient.cpp
    ${PROJECT_SOURCE_DIR}/test/common/fakemiddleware.h
    ${PROJECT_SOURCE_DIR}/src/transport/middlewareclient.cpp
    ${PROJECT_SOURCE_DIR}/include/transport/middlewareclient.h
    ${PROJECT_SOURCE_DIR}/include/transport/middlewarecommand.h
)

target_include_directories(MiddlewareClientTest PRIVATE ${PROJECT_SOURCE_DIR})

target_link_libraries(MiddlewareClientTest PRIVATE
    Qt6::Core Qt6::Network Qt6::WebSockets Qt6::Test)

add_test(NAME MiddlewareClientTest COMMAND MiddlewareClientTest)
