cmake_minimum_required(VERSION 3.25)
project(NativeIDE LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Clean build - no warnings as errors
if(MSVC)
    add_compile_options(/W3 /GS)
    add_compile_definitions(UNICODE _UNICODE)
endif()

# Single source file
add_executable(NativeIDE WIN32 src/main.cpp)

# Windows libraries
if(WIN32)
    target_link_libraries(NativeIDE user32 gdi32 kernel32 comctl32 shell32 comdlg32)
endif()

# Static runtime for portability
if(MSVC)
    set_property(TARGET NativeIDE PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()