QT += qml quick

CONFIG += c++17 link_pkgconfig

# Name of your executable target
TARGET = TerrierView
TEMPLATE = app

# Automatically handle deployment destinations for embedded Linux
target.path = /usr/bin
INSTALLS += target

# Core application source files
HEADERS += \
    pipeline_controller.h

SOURCES += \
    main.cpp \
    pipeline_controller.cpp

RESOURCES += qml.qrc

# ==============================================================================
# GStreamer Integration via pkg-config
# ==============================================================================
# Note: qml6glsink depends on gstreamer-gl-1.0 to share EGL contexts properly
PKGCONFIG += \
    gstreamer-1.0 \
    gstreamer-video-1.0 \
    gstreamer-gl-1.0

# Optional: Add compiler flags for optimization on the TI AM62x (Cortex-A53)
QMAKE_CXXFLAGS += -O3 -Wall -Wextra
