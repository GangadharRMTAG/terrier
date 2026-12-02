# @file test/SettingsManagerTest/CMakeLists.txt
# @brief Builds the QTest suite for the SettingsManager class.

qt_add_executable(SettingsManagerTest
    tst_settingsmanager.cpp
    ${PROJECT_SOURCE_DIR}/src/viewmodels/settingsmanager.cpp
    ${PROJECT_SOURCE_DIR}/include/viewmodels/settingsmanager.h
)

target_include_directories(SettingsManagerTest PRIVATE ${PROJECT_SOURCE_DIR})

# Qt6::Qml provides qqmlregistration.h used by QML_ELEMENT.
target_link_libraries(SettingsManagerTest PRIVATE Qt6::Core Qt6::Qml Qt6::Test)

add_test(NAME SettingsManagerTest COMMAND SettingsManagerTest)
