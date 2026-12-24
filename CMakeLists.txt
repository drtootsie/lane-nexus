cmake_minimum_required(VERSION 3.16)
project(lane_nexus VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

set(SOURCES
    src/main.cpp
    src/Map.cpp
    src/Game.cpp
    src/Renderer.cpp
    src/Audio.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    add_executable(lane_nexus WIN32 ${SOURCES})
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Package.appxmanifest
        ${CMAKE_CURRENT_BINARY_DIR}/Package.appxmanifest
        COPYONLY
    )
    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/uwp/Assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
else()
    add_executable(lane_nexus ${SOURCES})
endif()

target_include_directories(lane_nexus PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${SDL2_INCLUDE_DIRS}
)

if(TARGET SDL2::SDL2)
    target_link_libraries(lane_nexus PRIVATE
        $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
        SDL2::SDL2
    )
else()
    target_link_libraries(lane_nexus PRIVATE ${SDL2_LIBRARIES})
endif()

if(MSVC)
    target_compile_options(lane_nexus PRIVATE /W4)
else()
    target_compile_options(lane_nexus PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING AND NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    add_executable(lane_nexus_tests tests/smoke_test.cpp src/Map.cpp src/Game.cpp)
    target_include_directories(lane_nexus_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(lane_nexus_tests PRIVATE /W4)
    else()
        target_compile_options(lane_nexus_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME lane_nexus_smoke COMMAND lane_nexus_tests)
endif()
