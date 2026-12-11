cmake_minimum_required(VERSION 3.16)
project(NovidiaDay LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ---- Dependencies (downloaded automatically, nothing to install by hand) ----
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(JSON_Install OFF CACHE INTERNAL "")

if(EMSCRIPTEN)
  set(PLATFORM Web CACHE STRING "" FORCE)   # raylib HTML5 backend
endif()

FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE)
FetchContent_Declare(json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib json)

# ---- The game ----
add_executable(novidia
  src/main.cpp
  src/engine.cpp
  src/data.cpp
  src/art.cpp
  src/menus.cpp
  src/level.cpp
  src/battle.cpp
  src/minigames.cpp
  src/arcade.cpp
  src/labs.cpp
  src/labs2.cpp
  src/labs3.cpp)
target_link_libraries(novidia PRIVATE raylib nlohmann_json::nlohmann_json)
# Lets the game find data/ in the source tree no matter where the exe ends up.
target_compile_definitions(novidia PRIVATE NOVIDIA_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

if(MSVC)
  target_compile_options(novidia PRIVATE /utf-8 /W3 /wd4244 /wd4305 /wd4267)
  target_compile_definitions(novidia PRIVATE _CRT_SECURE_NO_WARNINGS)
  set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT novidia)
else()
  target_compile_options(novidia PRIVATE -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-parameter)
endif()

# Put the executable directly in the build folder for every generator/config,
# so the run command is the same everywhere: build/novidia(.exe)
set_target_properties(novidia PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}"
  RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}"
  VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

# ---- Browser build (optional): emcmake cmake -B build-web && cmake --build build-web ----
# Produces build-web/novidia.js with the wasm and data/ embedded; web/index.html loads it.
if(EMSCRIPTEN)
  set_target_properties(novidia PROPERTIES SUFFIX ".js")
  target_compile_options(novidia PRIVATE -fexceptions)
  target_link_options(novidia PRIVATE
    -fexceptions -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sSINGLE_FILE=1
    -sEXPORTED_FUNCTIONS=_main,_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPF32,HEAPU8
    "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$UTF8ToString,$stringToUTF8,$lengthBytesUTF8"
    --embed-file "${CMAKE_SOURCE_DIR}/data@/data")
  configure_file("${CMAKE_SOURCE_DIR}/web/index.html" "${CMAKE_BINARY_DIR}/index.html" COPYONLY)
endif()
