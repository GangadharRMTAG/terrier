cmake_minimum_required(VERSION 3.19)
project(anixrfmiddleware LANGUAGES CXX)

include(CTest)

add_subdirectory(Common)
add_subdirectory(Coordinator)
add_subdirectory(SettingsManager)
add_subdirectory(XrfDaemon)
add_subdirectory(ResultManager)
