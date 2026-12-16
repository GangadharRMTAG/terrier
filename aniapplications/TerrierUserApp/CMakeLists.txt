# @file CMakeLists.txt
# @brief Configures the TerrierApplication CMake build.

cmake_minimum_required(VERSION 3.16)

project(TerrierApplication LANGUAGES CXX)

# Default to an optimised build: a device build configured without
# -DCMAKE_BUILD_TYPE would otherwise compile without -O2.
get_property(TERRIER_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT TERRIER_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type (Debug, Release, RelWithDebInfo, MinSizeRel)" FORCE)
    message(STATUS "No build type given; using Release")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Charts Network WebSockets )

qt_standard_project_setup(REQUIRES 6.5)

# QML files in subdirectories import the module explicitly ("import Terrier"),
# so per-directory qmldir files are not generated (they make that import ambiguous).
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 OLD)
endif()

if(CMAKE_CXX_COMPILER MATCHES "arm-poky-linux-gnueabi" OR CMAKE_SYSROOT MATCHES "cortexa9t2hf-neon-poky-linux-gnueabi")
    add_compile_definitions(PLAT_LINUX_IMX6)
endif()

qt_add_executable(TerrierApplication
    main.cpp

    # Sources
    src/appinterface.cpp
    src/managers/remoteanalysismanager.cpp
    src/transport/middlewareclient.cpp

    src/viewmodels/chemistrytablevm.cpp
    src/viewmodels/testresultlistmodel.cpp


    # Headers
    include/appinterface.h
    include/managers/remoteanalysismanager.h

    include/transport/middlewareclient.h
    include/transport/middlewarecommand.h
    include/viewmodels/chemistrytablevm.h
    include/viewmodels/testresultlistmodel.h


    # Resources (fonts and images; QML files are part of the Terrier QML module below)
    qml/fonts/fonts.qrc
    qml/images/resource.qrc
    include/viewmodels/methodlistvm.h
    src/viewmodels/methodlistvm.cpp
    include/viewmodels/settingsmanager.h
    src/viewmodels/settingsmanager.cpp
    include/model.h
    src/model.cpp
)

# Refuse unencrypted ws:// connections to remote (non-loopback) middleware.
# Turn on once the middleware serves wss:// (QWebSocketServer::SecureMode).
option(TERRIER_REQUIRE_TLS_FOR_REMOTE "Only allow wss:// for remote middleware" OFF)
if(TERRIER_REQUIRE_TLS_FOR_REMOTE)
    target_compile_definitions(TerrierApplication PRIVATE TERRIER_REQUIRE_TLS_FOR_REMOTE)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(TerrierApplication PRIVATE -Wall -Wextra)
elseif(MSVC)
    target_compile_options(TerrierApplication PRIVATE /W4)
endif()

target_include_directories(TerrierApplication PRIVATE
    .
    include
    include/managers
    include/transport
    include/viewmodels
)

# ---------------------------------------------------------------------------
# QML module "Terrier"
#
# All QML/JS files and the C++ types annotated with QML_ELEMENT / QML_SINGLETON
# are registered here, so the QML tooling (qmllint, qmlcachegen, qmlls) knows
# every type. Files keep their on-disk layout below qml/ in the module
# (e.g. qml/Pages/LoginPage.qml -> qrc:/qt/qml/Terrier/Pages/LoginPage.qml).
# ---------------------------------------------------------------------------
set(TERRIER_QML_FILES
    qml/Main.qml
    qml/Components/ActionBar.qml
    qml/Components/BatteryIcon.qml
    qml/Components/BurgerMenu.qml
    qml/Components/ConnectionDialog.qml
    qml/Components/CustomCheckBox.qml
    qml/Components/CustomDropdown.qml
    qml/Components/CustomRadioButton.qml
    qml/Components/DottedLine.qml
    qml/Components/FavoritesPanel.qml
    qml/Components/FlatButton.qml
    qml/Components/Header.qml
    qml/Components/KeyboardLoader.qml
    qml/Components/MainApp.qml
    qml/Components/PageManager.qml
    qml/Components/StatusBar.qml
    qml/Components/TextInputField.qml
    qml/Data/ActionData.qml
    qml/Data/ElementData.js
    qml/Data/UiDummyData.qml
    qml/Components/AppText.qml
    qml/Pages/BeamConfiguration.qml
    qml/Pages/ChemistryTable.qml
    qml/Pages/ElementOrderPage.qml
    qml/Pages/ElementSuite.qml
    qml/Pages/ExportSettingPage.qml
    qml/Pages/GradeMatchPage.qml
    qml/Pages/GradeSpec.qml
    qml/Pages/LoginPage.qml
    qml/Pages/MainMenuPage.qml
    qml/Pages/MethodDisplay.qml
    qml/Pages/MultipleTests.qml
    qml/Pages/NotesPanel.qml
    qml/Pages/NotesSettingsPage.qml
    qml/Pages/RecentHistoryPage.qml
    qml/Pages/SettingsPage.qml
    qml/Pages/SpectrumChart.qml
    qml/Pages/TestingMenuPage.qml
    qml/Pages/ThemePage.qml
    qml/Pages/UserFactorPage.qml
    qml/Singletons/ActionDefinitions.qml
    qml/Singletons/AppShell.qml
    qml/Singletons/Styles.qml
    # Generated from design/tokens/figma-tokens.json by script/generate_tokens.py
    qml/Tokens/DesignTokens.qml
)

foreach(qml_file IN LISTS TERRIER_QML_FILES)
    string(REGEX REPLACE "^qml/" "" qml_alias "${qml_file}")
    set_source_files_properties(${qml_file} PROPERTIES QT_RESOURCE_ALIAS "${qml_alias}")
endforeach()

set_source_files_properties(
    qml/Singletons/Styles.qml
    qml/Singletons/ActionDefinitions.qml
    qml/Singletons/AppShell.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(TerrierApplication
    URI Terrier
    VERSION 1.0
    QML_FILES ${TERRIER_QML_FILES}
)

target_link_libraries(TerrierApplication PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    Qt6::Charts
    Qt6::Network
    Qt6::WebSockets
)

set_target_properties(TerrierApplication PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ---------------------------------------------------------------------------
# Unit tests (QTest) - host builds only. Run with: ctest -C <config>
# ---------------------------------------------------------------------------
option(TERRIER_BUILD_TESTS "Build the TerrierUserApp unit tests" ON)
if(TERRIER_BUILD_TESTS AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    add_subdirectory(test)
endif()

# Linux (non-Android) install rules only
if(NOT ANDROID)
    install(TARGETS TerrierApplication
        RUNTIME DESTINATION /opt/TerrierApplication/bin
    )
endif()

if(WIN32)
    set_target_properties(TerrierApplication PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Android configuration
if(ANDROID)
    set_target_properties(TerrierApplication PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()
