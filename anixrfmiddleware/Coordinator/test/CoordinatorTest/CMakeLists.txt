qt_add_executable(CoordinatorTest
    main.cpp
)

qt_add_resources(CoordinatorTest "messages"
    PREFIX "/messages"
    BASE "json"
    FILES
        json/AdminLogin.json
        json/FactoryLogin.json
        json/ClientHandshake.json
        json/FailedLogin.json
)

add_custom_command(
    TARGET CoordinatorTest
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_SOURCE_DIR}/json/loginInfo.json
        ${CMAKE_CURRENT_BINARY_DIR}/json/loginInfo.json
)

find_package(Qt6 REQUIRED COMPONENTS Test WebSockets)

target_link_libraries(CoordinatorTest
    PRIVATE Qt6::Core Qt6::Test Qt6::WebSockets
)

add_test(NAME CoordinatorTest COMMAND CoordinatorTest)
