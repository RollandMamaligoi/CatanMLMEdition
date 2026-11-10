cmake_minimum_required(VERSION 3.25)

project(Catan
    VERSION 0.1.0
    DESCRIPTION "Catan - IS project"
    LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global settings (same for everyone, regardless of IDE or OS)
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Groups targets into folders in the Visual Studio solution view.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Put every .exe/.dll in one folder so the UI and tests find each other's DLLs on Windows.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

option(CATAN_BUILD_TESTS "Build the CatanTests project" ON)
option(CATAN_BUILD_UI "Build the CatanUI project" ON)

# Warnings applied to our own targets only (not to GoogleTest).
function(catan_set_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus)
    else ()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif ()
endfunction()

# ---------------------------------------------------------------------------
# Projects:  UI -> Logic <- Tests
# ---------------------------------------------------------------------------
add_subdirectory(CatanLogic)

if (CATAN_BUILD_UI)
    add_subdirectory(CatanUI)
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT CatanUI)
endif ()

if (CATAN_BUILD_TESTS)
    enable_testing()
    add_subdirectory(CatanTests)
endif ()
