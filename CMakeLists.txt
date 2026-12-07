cmake_minimum_required(VERSION 3.10)
project(notZelda)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output directory

set(GAME_DIR ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${GAME_DIR})
file(MAKE_DIRECTORY ${GAME_DIR}/config)

# Projects that already keep the level in bin/config can use it there.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/config/level1.txt)
    configure_file(config/level1.txt ${GAME_DIR}/config/level1.txt COPYONLY)
endif()

# Include new gameplay files automatically.
file(GLOB_RECURSE SRC_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM SRC_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Scene_Arena.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Scene_ArenaUI.cpp
)

# ImGui core sources
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libs/imgui)
add_executable(notZelda
    ${SRC_FILES}
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui-SFML.cpp
)

# Include directories
target_include_directories(notZelda PRIVATE
    include
    ${IMGUI_DIR}
)

# Find SFML and OpenGL
find_package(SFML 2.5 COMPONENTS graphics window system audio REQUIRED)
find_package(OpenGL REQUIRED)

# Link everything
target_link_libraries(notZelda PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
    sfml-audio
    OpenGL::GL
)


# Run target
add_custom_target(run
    COMMAND $<TARGET_FILE:notZelda>
    DEPENDS notZelda
    WORKING_DIRECTORY ${GAME_DIR}
    VERBATIM
)
