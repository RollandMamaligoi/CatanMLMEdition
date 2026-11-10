# CatanTests: GoogleTest + GoogleMock. Downloaded automatically on first configure,
# so nobody has to install anything by hand.

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# MSVC: use the same runtime (/MD) as our code, otherwise linking fails.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES FOLDER "ThirdParty")

file(GLOB_RECURSE CATAN_TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

add_executable(CatanTests ${CATAN_TEST_SOURCES})

target_include_directories(CatanTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}               # mocks/
    ${PROJECT_SOURCE_DIR}/CatanLogic/src)     # tests may use the concrete classes

target_link_libraries(CatanTests PRIVATE CatanLogic GTest::gmock_main)
catan_set_warnings(CatanTests)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${CATAN_TEST_SOURCES})

# Registers every TEST() with CTest, so CLion, Visual Studio Test Explorer
# and `ctest` all see the individual tests.
include(GoogleTest)
gtest_discover_tests(CatanTests DISCOVERY_MODE PRE_TEST)
