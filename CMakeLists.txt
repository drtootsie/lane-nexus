cmake_minimum_required(VERSION 3.16)
project(lane_nexus VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

add_executable(lane_nexus
    src/main.cpp
    src/Map.cpp
    src/Game.cpp
    src/Renderer.cpp
)

target_include_directories(lane_nexus PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
)

if(TARGET SDL2::SDL2)
    target_link_libraries(lane_nexus PRIVATE SDL2::SDL2)
    if(TARGET SDL2::SDL2main)
        target_link_libraries(lane_nexus PRIVATE SDL2::SDL2main)
    endif()
else()
    target_link_libraries(lane_nexus PRIVATE ${SDL2_LIBRARIES})
endif()

if(MSVC)
    target_compile_options(lane_nexus PRIVATE /W4)
else()
    target_compile_options(lane_nexus PRIVATE -Wall -Wextra -Wpedantic)
endif()
