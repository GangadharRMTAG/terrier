qt_add_executable(XrfApiMessageTest
    main.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Test)

target_link_libraries(XrfApiMessageTest
    PRIVATE
        Common
        Qt6::Core
        Qt6::Test
)

add_test(NAME XrfApiMessageTest COMMAND XrfApiMessageTest)
