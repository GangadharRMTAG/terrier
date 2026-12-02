cmake_minimum_required(VERSION 3.16)

project(Common LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core WebSockets)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS WebSockets)

add_library(Common SHARED
  Common_global.h
  xrfmiddlewaremessage.cpp
  xrfmiddlewaremessage.h
  xrfapimessage.cpp
  xrfapimessage.h
  xrfmiddlewareprocess.cpp
  xrfmiddlewareprocess.h
  xrfoffsetdatetime.h
)

set_target_properties(Common PROPERTIES
    DEFINE_SYMBOL "COMMON_LIBRARY"
)
target_link_libraries(Common 
  PRIVATE 
    Qt6::Core 
    Qt6::WebSockets)

target_compile_definitions(Common PRIVATE COMMON_LIBRARY)
add_subdirectory(test/XrfMiddlewareProcessTest)
add_subdirectory(test/XrfApiMessageTest)
add_subdirectory(test/XrfOffsetDataTimeTest)
