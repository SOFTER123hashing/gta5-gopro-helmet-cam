cmake_minimum_required(VERSION 3.20)
project(GoProHelmetCam LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(GoProHelmetCam SHARED
    src/main.cpp
    src/script.cpp
    src/script.h
    src/shv_bridge.h
)

set_target_properties(GoProHelmetCam PROPERTIES
    SUFFIX ".asi"
    PREFIX ""
)
