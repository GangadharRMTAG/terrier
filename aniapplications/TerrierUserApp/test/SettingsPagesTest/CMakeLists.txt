# @file test/SettingsPagesTest/CMakeLists.txt
# @brief Builds the QTest suite that runs the real settings pages against a simulated device.

qt_add_executable(SettingsPagesTest
    tst_settingspages.cpp
    ${PROJECT_SOURCE_DIR}/src/appinterface.cpp
    ${PROJECT_SOURCE_DIR}/include/appinterface.h
    ${PROJECT_SOURCE_DIR}/src/managers/remoteanalysismanager.cpp
    ${PROJECT_SOURCE_DIR}/include/managers/remoteanalysismanager.h
    ${PROJECT_SOURCE_DIR}/src/transport/middlewareclient.cpp
    ${PROJECT_SOURCE_DIR}/include/transport/middlewareclient.h
    ${PROJECT_SOURCE_DIR}/include/transport/middlewarecommand.h
    ${PROJECT_SOURCE_DIR}/src/viewmodels/chemistrytablevm.cpp
    ${PROJECT_SOURCE_DIR}/include/viewmodels/chemistrytablevm.h
    ${PROJECT_SOURCE_DIR}/src/viewmodels/methodlistvm.cpp
    ${PROJECT_SOURCE_DIR}/include/viewmodels/methodlistvm.h
    ${PROJECT_SOURCE_DIR}/src/viewmodels/settingsmanager.cpp
    ${PROJECT_SOURCE_DIR}/include/viewmodels/settingsmanager.h
    ${PROJECT_SOURCE_DIR}/src/viewmodels/testresultlistmodel.cpp
    ${PROJECT_SOURCE_DIR}/include/viewmodels/testresultlistmodel.h
    ${PROJECT_SOURCE_DIR}/src/model.cpp
    ${PROJECT_SOURCE_DIR}/include/model.h
    ${PROJECT_SOURCE_DIR}/qml/fonts/fonts.qrc
    ${PROJECT_SOURCE_DIR}/qml/images/resource.qrc
)

target_include_directories(SettingsPagesTest PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/include/managers
    ${PROJECT_SOURCE_DIR}/include/transport
    ${PROJECT_SOURCE_DIR}/include/viewmodels
)

# The application's QML files under the same module name and resource paths.
# Source file properties are per directory, so they are set again here.
set(TEST_QML_FILES)
foreach(qml_file IN LISTS TERRIER_QML_FILES)
    string(REGEX REPLACE "^qml/" "" qml_alias "${qml_file}")
    set(qml_path "${PROJECT_SOURCE_DIR}/${qml_file}")
    set_source_files_properties(${qml_path} PROPERTIES QT_RESOURCE_ALIAS "${qml_alias}")
    if(qml_file MATCHES "^qml/Singletons/")
        set_source_files_properties(${qml_path} PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
    endif()
    list(APPEND TEST_QML_FILES "${qml_path}")
endforeach()

qt_add_qml_module(SettingsPagesTest
    URI Terrier
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Terrier"
    NO_CACHEGEN
    NO_LINT
    QML_FILES ${TEST_QML_FILES}
)

target_link_libraries(SettingsPagesTest PRIVATE
    Qt6::Core Qt6::Quick Qt6::Qml Qt6::Charts Qt6::Network Qt6::WebSockets Qt6::Test)

add_test(NAME SettingsPagesTest COMMAND SettingsPagesTest)
set_tests_properties(SettingsPagesTest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
