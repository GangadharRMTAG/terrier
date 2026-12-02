# @file test/ModelTest/CMakeLists.txt
# @brief Builds the QTest suite for the Model class.

qt_add_executable(ModelTest
    tst_model.cpp
    ${PROJECT_SOURCE_DIR}/src/model.cpp
    ${PROJECT_SOURCE_DIR}/include/model.h
)

qt_add_resources(ModelTest "modeljson"
    PREFIX "/json"
    BASE "json"
    FILES
        json/FullResult.json
        json/PartialResult.json
        json/InvalidJson.json
)

target_include_directories(ModelTest PRIVATE ${PROJECT_SOURCE_DIR})

target_link_libraries(ModelTest PRIVATE Qt6::Core Qt6::Test)

add_test(NAME ModelTest COMMAND ModelTest)
