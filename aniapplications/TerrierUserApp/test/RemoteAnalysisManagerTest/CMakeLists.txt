# @file test/RemoteAnalysisManagerTest/CMakeLists.txt
# @brief Builds the QTest suite for RemoteAnalysisManager response handling.

qt_add_executable(RemoteAnalysisManagerTest
    tst_remoteanalysismanager.cpp
    ${PROJECT_SOURCE_DIR}/test/common/fakemiddleware.h
    ${PROJECT_SOURCE_DIR}/src/managers/remoteanalysismanager.cpp
    ${PROJECT_SOURCE_DIR}/include/managers/remoteanalysismanager.h
    ${PROJECT_SOURCE_DIR}/src/transport/middlewareclient.cpp
    ${PROJECT_SOURCE_DIR}/include/transport/middlewareclient.h
    ${PROJECT_SOURCE_DIR}/include/transport/middlewarecommand.h
    ${PROJECT_SOURCE_DIR}/src/model.cpp
    ${PROJECT_SOURCE_DIR}/include/model.h
)

target_include_directories(RemoteAnalysisManagerTest PRIVATE ${PROJECT_SOURCE_DIR})

# Qt6::Qml provides qqmlregistration.h used by QML_ELEMENT.
target_link_libraries(RemoteAnalysisManagerTest PRIVATE
    Qt6::Core Qt6::Qml Qt6::Network Qt6::WebSockets Qt6::Test)

add_test(NAME RemoteAnalysisManagerTest COMMAND RemoteAnalysisManagerTest)
