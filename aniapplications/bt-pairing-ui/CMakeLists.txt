cmake_minimum_required(VERSION 3.16)

project(EmbeddedBluetoothConsole VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml DBus)

qt_standard_project_setup()

# Define the executable target and embed your QML deployment footprint
qt_add_executable(EmbeddedBluetoothConsole
    src/main.cpp
    src/bluetoothmanager.h
    src/bluetoothmanager.cpp
    src/bluetoothagent.h
    src/bluetoothagent.cpp
)

# Bundle QML elements into the built-in Qt Resource framework (qrc) automatically
qt_add_qml_module(EmbeddedBluetoothConsole
    URI EmbeddedBluetooth
    VERSION 1.0
    QML_FILES
        src/Main.qml
        src/PinDialog.qml
)

target_link_libraries(EmbeddedBluetoothConsole PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
)

install(TARGETS EmbeddedBluetoothConsole RUNTIME DESTINATION bin)
