# @file test/CMakeLists.txt
# @brief Unit test suites for TerrierUserApp (QTest).

find_package(Qt6 REQUIRED COMPONENTS Test)

add_subdirectory(MiddlewareClientTest)
add_subdirectory(ModelTest)
add_subdirectory(RemoteAnalysisManagerTest)
add_subdirectory(SettingsManagerTest)
add_subdirectory(SettingsPagesTest)
