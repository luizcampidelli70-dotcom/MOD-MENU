cmake_minimum_required(VERSION 3.18.1)
project(GooseModMenu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    dobby
    GIT_REPOSITORY https://github.com/jmpews/Dobby.git
    GIT_TAG        master
    PATCH_COMMAND  git apply --whitespace=nowarn ${CMAKE_CURRENT_SOURCE_DIR}/dobby-android-fix.patch
)

# This project uses DobbyHook directly; the optional ELF symbol resolver is not needed.
set(Plugin.SymbolResolver OFF CACHE BOOL "" FORCE)
set(DOBBY_DEBUG OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_TEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(dobby)

add_library(GooseModMenu SHARED
    src/main.cpp
    src/il2cpp_api.cpp
)

target_include_directories(GooseModMenu PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GooseModMenu PRIVATE
    dobby_static
    log
    android
)
