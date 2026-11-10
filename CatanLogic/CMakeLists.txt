# CatanLogic: static library with all game rules. Knows nothing about the UI.
#
#   include/api/  -> PUBLIC: interfaces, enums, simple structs, GameFactory.
#                    The only folder CatanUI can see.
#   src/          -> PRIVATE: concrete classes (Game, Board, Player, Bank, ...).
#                    Visible to CatanTests, never to CatanUI.

file(GLOB_RECURSE CATAN_LOGIC_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h)
file(GLOB_RECURSE CATAN_LOGIC_API_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/api/*.h)

add_library(CatanLogic STATIC ${CATAN_LOGIC_SOURCES} ${CATAN_LOGIC_API_HEADERS})

target_include_directories(CatanLogic
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

catan_set_warnings(CatanLogic)

# Shows api/ and src/ as separate folders in Visual Studio.
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${CATAN_LOGIC_SOURCES} ${CATAN_LOGIC_API_HEADERS})
