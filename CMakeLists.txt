cmake_minimum_required(VERSION 3.16)
project(PixelKnight_RPG VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3 COMPONENTS Graphics Audio Window System REQUIRED)

add_executable(pixel_knight_rpg
    src/main.cpp
    src/Game.cpp
    src/Player.cpp
    src/Enemy.cpp
    src/Level.cpp
    src/Particles.cpp
    src/AudioManager.cpp
)

target_include_directories(pixel_knight_rpg PRIVATE include)
target_link_libraries(pixel_knight_rpg PRIVATE SFML::Graphics SFML::Audio SFML::Window SFML::System)

if(MINGW)
    target_link_options(pixel_knight_rpg PRIVATE -mwindows)
elseif(MSVC)
    target_compile_options(pixel_knight_rpg PRIVATE /W4)
else()
    target_compile_options(pixel_knight_rpg PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET pixel_knight_rpg POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:pixel_knight_rpg>/assets
)
