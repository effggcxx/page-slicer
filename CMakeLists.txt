cmake_minimum_required(VERSION 3.20)
project(PageSlicer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(qpdf CONFIG REQUIRED)

add_executable(PageSlicer WIN32 src/main.cpp)
target_link_libraries(PageSlicer PRIVATE qpdf::libqpdf comdlg32)
# qpdf's exported static target names zlib (zs.lib) without its folder.
if(DEFINED VCPKG_INSTALLED_DIR)
    target_link_directories(PageSlicer PRIVATE
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/$<$<CONFIG:Debug>:debug/>lib")
endif()
target_compile_definitions(PageSlicer PRIVATE UNICODE _UNICODE)
if(MSVC)
    target_compile_options(PageSlicer PRIVATE /W4 /permissive- /utf-8)
    set_property(TARGET PageSlicer PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
