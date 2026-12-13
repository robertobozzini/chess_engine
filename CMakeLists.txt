cmake_minimum_required(VERSION 3.16)
project(chess_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# raylib viene scaricata e compilata insieme al progetto
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

find_package(Threads REQUIRED)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(chess ${SOURCES})
target_link_libraries(chess PRIVATE raylib Threads::Threads)

if(MINGW)
    target_link_options(chess PRIVATE -static)
endif()
# eseguibile nella root, accanto ad Assets/ ($<1:...> evita la sottocartella Release/ di Visual Studio)
set_target_properties(chess PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}>")

