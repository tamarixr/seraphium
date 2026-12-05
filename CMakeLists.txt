cmake_minimum_required(VERSION 3.21)
project(Seraphium VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Seraphium alpha supports Windows x64 only")
endif()
if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Set GEODE_SDK to the Geode SDK directory")
endif()
find_program(CARGO_EXECUTABLE cargo REQUIRED)

set(RUST_TARGET_DIR "${CMAKE_CURRENT_BINARY_DIR}/rust-target")
set(RUST_LIBRARY "${RUST_TARGET_DIR}/x86_64-pc-windows-msvc/release/seraphium_core.lib")
add_custom_target(seraphium_rust
    COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${RUST_TARGET_DIR}"
        "${CARGO_EXECUTABLE}" build --locked --release --target x86_64-pc-windows-msvc -p seraphium-core
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    BYPRODUCTS "${RUST_LIBRARY}"
    VERBATIM
)
add_library(${PROJECT_NAME} SHARED geode/src/entry.cpp geode/src/menu_bridge.cpp geode/src/performance.cpp geode/src/atlas_stream.cpp geode/src/sprite_renderer.cpp geode/src/trigger_remaps.cpp)
add_dependencies(${PROJECT_NAME} seraphium_rust)
target_include_directories(${PROJECT_NAME} PRIVATE geode/include)
target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
add_subdirectory("$ENV{GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode")
setup_geode_mod(${PROJECT_NAME} LINK_TYPE PRIVATE)
target_link_libraries(${PROJECT_NAME} PRIVATE "${RUST_LIBRARY}"
    advapi32 bcrypt dbghelp gdi32 opengl32 ntdll synchronization user32 userenv ws2_32)
