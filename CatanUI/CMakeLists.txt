# CatanUI: executable. Sees only CatanLogic/include/api (through the PUBLIC include dir).
# The graphics framework (Qt / SFML / Dear ImGui) is still to be decided by the team;
# when it is, add it here (FetchContent for SFML/ImGui, find_package for Qt).

file(GLOB_RECURSE CATAN_UI_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h)

add_executable(CatanUI ${CATAN_UI_SOURCES})
target_link_libraries(CatanUI PRIVATE CatanLogic)
catan_set_warnings(CatanUI)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${CATAN_UI_SOURCES})
