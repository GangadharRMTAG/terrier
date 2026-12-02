qt_add_executable(XrfOffsetDataTimeTest
    main.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Test)

target_link_libraries(XrfOffsetDataTimeTest
    PRIVATE
        Common
        Qt6::Core
        Qt6::Test
)

add_test(NAME XrfOffsetDataTimeTest COMMAND XrfOffsetDataTimeTest)
