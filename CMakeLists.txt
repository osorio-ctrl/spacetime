cmake_minimum_required(VERSION 3.22.1)
project(Spacetime LANGUAGES CXX)
file(GLOB APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/native/*.cpp")
add_library(spacetime SHARED ${APP_SOURCES})
target_compile_features(spacetime PRIVATE cxx_std_20)
target_compile_options(spacetime PRIVATE -fexceptions -frtti -Wall -Wextra -Wno-missing-field-initializers)
target_include_directories(spacetime PRIVATE native)
target_link_libraries(spacetime PRIVATE android log vulkan z)
# VMA declares nullability on its public API but not on its internal types.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set_source_files_properties(native/renderer.cpp PROPERTIES
        COMPILE_OPTIONS "-Wno-nullability-completeness")
endif()
